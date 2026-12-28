/*
 *  wifi_ESP32.cpp - WiFi i strona WWW: joystick, przyciski, tekst, gry
 *
 *  RetroBreadbox - Frodo 4.5 na ESP32-S3
 *
 *  Siec: WIFI_SSID / wifi.cfg w MAIN_DIR (Twoja siec), a gdy brak albo sie nie uda
 *  - wlasna siec ESP32 (AP) WIFI_AP_SSID, adres http://192.168.4.1
 *  W obu przypadkach tez http://c64.local (mDNS, WIFI_HOSTNAME).
 *
 *  Serwer: esp_http_server z ESP-IDF (z WebSocket), zadanie na rdzeniu 0.
 *    GET  /, /joy1, /joy2, /pad, /games, /wifi   strona (webpage_ESP32.h)
 *    WS   /ws                   "1:bity" "2:bity" joysticki, "B:maska" przyciski, "t tekst"
 *    GET  /api/files?dir=       pliki i foldery w GAMES_DIR (JSON)
 *    POST /api/upload?path=     nowy plik (cialo = plik)
 *    POST /api/run?path=        uruchom gre
 *    POST /api/delete?path=     usun plik albo pusty folder
 *    POST /api/ctl?c=&swap=&analog=   ustawienia strony JOY 1 / JOY 2 / PAD (web.cfg)
 *    POST /api/shot?force=      print screen gry; 409 "basic" = gra nie dziala
 *    GET/POST /api/wifi         ustawienia WiFi (wifi.cfg), POST /api/restart
 *
 *  Przyciski ze strony ida przez ESP32_InputSetVirtual(), wiec dzialaja
 *  w grze i w NAV dokladnie jak przyciski na plytce.
 */

#include "board_config.h"

#if WIFI_ENABLED

#include <Arduino.h>
#include <WiFi.h>
#include <ESPmDNS.h>
#include <LittleFS.h>
#include <esp_http_server.h>
#include <esp_heap_caps.h>
#include <esp_system.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

#include <dirent.h>
#include <sys/stat.h>
#include <sys/socket.h>
#include <unistd.h>

#include <algorithm>
#include <string>
#include <vector>

#include "log_ESP32.h"
#include "esp32_platform.h"
#include "lang_ESP32.h"
#include "shot_ESP32.h"
#include "version_ESP32.h"


// WiFi state for Info / web page, text in the current language (lang_ESP32.h)
enum { WI_STARTING, WI_ERR, WI_AP_ERR, WI_STA, WI_AP };
static int wifi_state = WI_STARTING;
static char wifi_detail[112] = "";		// "<ssid>, http://<ip>"
static httpd_handle_t server = nullptr;
static bool wifi_ok = false;


#include "webpage_ESP32.h"

static std::string page_html;	// PAGE with key names from board_config.h


/*
 *  Helpers
 */

static std::string url_decode(const char * s)
{
	std::string out;
	for (; *s; ++s) {
		if (*s == '%' && isxdigit((unsigned char) s[1]) && isxdigit((unsigned char) s[2])) {
			char hex[3] = { s[1], s[2], 0 };
			out += (char) strtol(hex, nullptr, 16);
			s += 2;
		} else if (*s == '+') {
			out += ' ';
		} else {
			out += *s;
		}
	}
	return out;
}

static std::string query_param(httpd_req_t * req, const char * key)
{
	size_t len = httpd_req_get_url_query_len(req);
	if (len == 0) return "";
	std::string q(len + 1, '\0');
	if (httpd_req_get_url_query_str(req, q.data(), len + 1) != ESP_OK) return "";
	char val[256];
	if (httpd_query_key_value(q.c_str(), key, val, sizeof(val)) != ESP_OK) return "";
	return url_decode(val);
}

// Path relative to GAMES_DIR ("dir/sub/file.d64"): no "..", no hidden names
static bool rel_path(const std::string & rel, std::string & path, bool allow_empty = false)
{
	if (rel.empty()) {
		path = GAMES_DIR;
		return allow_empty;
	}
	if (rel.size() > 200 || rel.find('\\') != std::string::npos) return false;
	size_t start = 0;
	while (start <= rel.size()) {
		size_t end = rel.find('/', start);
		if (end == std::string::npos) end = rel.size();
		std::string part = rel.substr(start, end - start);
		if (part.empty() || part[0] == '.') return false;
		start = end + 1;
	}
	path = std::string(GAMES_DIR) + "/" + rel;
	return true;
}

static bool is_game(const std::string & name)
{
	auto dot = name.rfind('.');
	if (dot == std::string::npos) return false;
	std::string e = name.substr(dot + 1);
	for (auto & c : e) c = tolower(c);
	static const char * const exts[] = { "d64", "g64", "x64", "t64", "prg", "crt", "tap" };
	return std::any_of(std::begin(exts), std::end(exts), [&](const char * x) { return e == x; });
}

static std::string json_str(const std::string & s)
{
	std::string o = "\"";
	for (unsigned char c : s) {
		if (c == '"' || c == '\\') { o += '\\'; o += c; }
		else if (c < 0x20) { char b[8]; snprintf(b, sizeof(b), "\\u%04x", c); o += b; }
		else o += c;
	}
	return o + "\"";
}

static esp_err_t send_text(httpd_req_t * req, const char * status, const char * text)
{
	httpd_resp_set_status(req, status);
	httpd_resp_set_type(req, "text/plain; charset=utf-8");
	return httpd_resp_send(req, text, HTTPD_RESP_USE_STRLEN);
}


/*
 *  Handlers
 */

/*
 *  Settings of the pages JOY 1, JOY 2 and PAD (web.cfg), the same for every phone.
 *  Used only by the server task. Line: "joy1 = <swap> <analog>"
 */

struct CtlCfg {
	const char * name;
	int swap;			// 1 = left and right side swapped
	int analog;			// 1 = stick, 0 = d-pad
};
static CtlCfg ctl_cfg[] = { { "joy1", 0, 1 }, { "joy2", 0, 1 }, { "pad", 0, 0 } };

static void read_ctl_cfg()
{
	FILE * f = fopen(WEB_CONFIG_FILE, "r");
	if (f == nullptr) return;
	char line[64], name[8];
	int swap, analog;
	while (fgets(line, sizeof(line), f)) {
		if (sscanf(line, "%7s = %d %d", name, &swap, &analog) != 3) continue;
		for (auto & c : ctl_cfg) {
			if (strcmp(c.name, name) == 0) { c.swap = swap != 0; c.analog = analog != 0; }
		}
	}
	fclose(f);
}

static bool write_ctl_cfg()
{
	FILE * f = fopen(WEB_CONFIG_FILE, "w");
	if (f == nullptr) return false;
	bool ok = fprintf(f, "# strona WWW: kontroler = zamiana_stron galka\n") > 0;
	for (auto & c : ctl_cfg) {
		ok = fprintf(f, "%s = %d %d\n", c.name, c.swap, c.analog) > 0 && ok;
	}
	return fclose(f) == 0 && ok;
}

static std::string ctl_json()
{
	std::string j = "{";
	for (auto & c : ctl_cfg) {
		if (j.size() > 1) j += ",";
		j += std::string("\"") + c.name + "\":{\"swap\":" + std::to_string(c.swap) + ",\"analog\":" + std::to_string(c.analog) + "}";
	}
	return j + "}";
}

static esp_err_t h_ctl(httpd_req_t * req)
{
	const std::string name = query_param(req, "c");
	for (auto & c : ctl_cfg) {
		if (name != c.name) continue;
		const CtlCfg old = c;
		c.swap = query_param(req, "swap") == "1";
		c.analog = query_param(req, "analog") == "1";
		if (! write_ctl_cfg()) {
			c = old;
			return send_text(req, "500 Internal Server Error", T(L_W_SET_ERR));
		}
		LOGF_WIFI("ustawienia %s: zamiana stron %d, galka %d\n", c.name, c.swap, c.analog);
		return send_text(req, "200 OK", "OK");
	}
	return send_text(req, "400 Bad Request", T(L_W_BAD_NAME));
}

// Picture of the running game: saved as SHOTS_DIR/<game>.png
static esp_err_t h_shot(httpd_req_t * req)
{
	switch (ESP32_ShotRequest(query_param(req, "force") == "1")) {
		case SHOT_OK:       break;
		case SHOT_NO_GAME:  return send_text(req, "404 Not Found", T(L_W_SHOT_NOGAME));
		case SHOT_BASIC:    return send_text(req, "409 Conflict", "basic");
		case SHOT_NAV_OPEN: return send_text(req, "503 Service Unavailable", T(L_W_SHOT_NAV));
		default:            return send_text(req, "500 Internal Server Error", T(L_SHOT_ERR));
	}
	return send_text(req, "200 OK", "OK");
}

// Page in the language set in NAV: %LANG% -> "pl", "en", ..., %LANGJSON% -> WWW(...) texts from lang_xx.h,
// %CTLJSON% -> settings of the control pages
static esp_err_t h_root(httpd_req_t * req)
{
	httpd_resp_set_type(req, "text/html; charset=utf-8");
	httpd_resp_set_hdr(req, "Cache-Control", "no-cache");		// language can change in NAV
	const std::string & p = page_html;
	size_t pos = 0;
	while (true) {
		size_t q = std::min(p.find("%LANG", pos), p.find("%CTLJSON%", pos));		// npos = the largest value
		if (q == std::string::npos) {
			httpd_resp_send_chunk(req, p.data() + pos, p.size() - pos);
			break;
		}
		httpd_resp_send_chunk(req, p.data() + pos, q - pos);
		if (p.compare(q, 10, "%LANGJSON%") == 0) {
			const char * j = ESP32_LangWebJson();
			httpd_resp_send_chunk(req, j, strlen(j));
			q += 10;
		} else if (p.compare(q, 6, "%LANG%") == 0) {
			httpd_resp_send_chunk(req, ESP32_LangCode(), HTTPD_RESP_USE_STRLEN);
			q += 6;
		} else if (p.compare(q, 9, "%CTLJSON%") == 0) {
			const std::string j = ctl_json();
			httpd_resp_send_chunk(req, j.data(), j.size());
			q += 9;
		} else {
			httpd_resp_send_chunk(req, p.data() + q, 1);
			q += 1;
		}
		pos = q;
	}
	return httpd_resp_send_chunk(req, nullptr, 0);
}

static esp_err_t h_ws(httpd_req_t * req)
{
	if (req->method == HTTP_GET) {
		LOGF_WIFI("joystick WWW polaczony\n");
		return ESP_OK;		// handshake done
	}
	httpd_ws_frame_t f = {};
	f.type = HTTPD_WS_TYPE_TEXT;
	esp_err_t r = httpd_ws_recv_frame(req, &f, 0);
	if (r != ESP_OK || f.len > 250) return r == ESP_OK ? ESP_FAIL : r;
	uint8_t buf[256];
	f.payload = buf;
	if (f.len && (r = httpd_ws_recv_frame(req, &f, f.len)) != ESP_OK) return r;
	buf[f.len] = 0;
	if (f.type != HTTPD_WS_TYPE_TEXT || f.len < 1) return ESP_OK;	// "V" and "R" have 1 character

	const char * arg = (const char *) buf + 2;
	if (buf[0] == 'B' && buf[1] == ':') {
		ESP32_InputSetVirtual(strtoul(arg, nullptr, 10) & 0x7ff);		// Pad: buttons IN_*
	} else if ((buf[0] == '1' || buf[0] == '2') && buf[1] == ':') {
		ESP32_InputSetWebJoy(buf[0] - '0', strtoul(arg, nullptr, 10));	// Joy 1 / Joy 2
	} else if (buf[0] == 't' && buf[1] == ' ') {
		ESP32_WebType(arg);				// page "Klawiatura": text field
	} else if (buf[0] == 'K' && buf[1] == ':') {
		ESP32_WebKeys(strtoull(arg, nullptr, 16));		// page "Klawiatura": mask of C64 keys
	} else if (buf[0] == 'R' && buf[1] == 0) {
		ESP32_WebRestore();
	} else if (buf[0] == 'V' && buf[1] == 0) {
		ESP32_VKbdToggle();					// keyboard on the LCD on / off
	}
	return ESP_OK;
}

static esp_err_t h_files(httpd_req_t * req)
{
	std::string dir;
	if (! rel_path(query_param(req, "dir"), dir, true)) {
		return send_text(req, "400 Bad Request", T(L_W_BAD_DIR));
	}
	mkdir(GAMES_DIR, 0777);
	std::string j = "{\"used\":" + std::to_string(ESP32_StorageUsed()) +
	                ",\"total\":" + std::to_string(ESP32_StorageTotal()) +
	                ",\"src\":\"" + (ESP32_StorageIsSD() ? "SD" : "flash") + "\"" +
	                ",\"wifi\":" + json_str(ESP32_WiFiInfo()) + ",\"entries\":[";
	bool first = true;
	if (DIR * d = opendir(dir.c_str())) {
		while (struct dirent * e = readdir(d)) {
			std::string n = e->d_name;
			if (n.empty() || n[0] == '.') continue;
			struct stat st;
			if (stat((dir + "/" + n).c_str(), &st) != 0) continue;
			const bool is_dir = S_ISDIR(st.st_mode);
			if (! is_dir && ! is_game(n)) continue;
			if (! first) j += ",";
			first = false;
			j += "{\"n\":" + json_str(n) + ",\"d\":" + (is_dir ? "1" : "0") + ",\"s\":" + std::to_string((long) st.st_size) + "}";
		}
		closedir(d);
	} else {
		return send_text(req, "404 Not Found", T(L_W_NO_DIR));
	}
	j += "]}";
	httpd_resp_set_type(req, "application/json");
	return httpd_resp_send(req, j.c_str(), j.size());
}

static void make_dirs(const std::string & file_path)
{
	for (size_t p = strlen(GAMES_DIR) + 1; (p = file_path.find('/', p)) != std::string::npos; ++p) {
		mkdir(file_path.substr(0, p).c_str(), 0777);
	}
}

static esp_err_t h_upload(httpd_req_t * req)
{
	std::string rel = query_param(req, "path"), path;
	if (! rel_path(rel, path) || ! is_game(rel)) {
		return send_text(req, "400 Bad Request", T(L_W_BAD_FILE));
	}
	const uint64_t free_b = ESP32_StorageTotal() - ESP32_StorageUsed();
	if (req->content_len + 16384 > free_b) {
		return send_text(req, "507 Insufficient Storage", T(L_W_NO_SPACE));
	}

	mkdir(GAMES_DIR, 0777);
	make_dirs(path);
	std::string tmp = path + ".part";
	FILE * f = fopen(tmp.c_str(), "wb");
	if (f == nullptr) {
		return send_text(req, "500 Internal Server Error", T(L_W_CREATE_ERR));
	}
	const size_t BUF = 4096;
	char * buf = (char *) malloc(BUF);
	size_t left = req->content_len;
	bool ok = buf != nullptr;
	while (ok && left > 0) {
		int n = httpd_req_recv(req, buf, std::min(left, BUF));
		if (n == HTTPD_SOCK_ERR_TIMEOUT) continue;
		if (n <= 0 || fwrite(buf, 1, n, f) != (size_t) n) { ok = false; break; }
		left -= n;
	}
	free(buf);
	fclose(f);
	if (! ok) {
		unlink(tmp.c_str());
		return send_text(req, "500 Internal Server Error", T(L_W_WRITE_ERR));
	}
	unlink(path.c_str());
	rename(tmp.c_str(), path.c_str());
	LOGF_WIFI("wgrano %s (%u B)\n", path.c_str(), (unsigned) req->content_len);
	return send_text(req, "200 OK", "OK");
}

static esp_err_t h_run(httpd_req_t * req)
{
	std::string rel = query_param(req, "path"), path;
	if (! rel_path(rel, path) || ! is_game(rel)) {
		return send_text(req, "400 Bad Request", T(L_W_BAD_NAME));
	}
	ESP32_NavRequestRun(path);
	return send_text(req, "200 OK", "OK");
}

static esp_err_t h_delete(httpd_req_t * req)
{
	std::string path;
	if (! rel_path(query_param(req, "path"), path)) {
		return send_text(req, "400 Bad Request", T(L_W_BAD_NAME));
	}
	struct stat st;
	if (stat(path.c_str(), &st) != 0) {
		return send_text(req, "404 Not Found", T(L_W_NO_FILE));
	}
	if (S_ISDIR(st.st_mode) ? rmdir(path.c_str()) != 0 : unlink(path.c_str()) != 0) {
		return send_text(req, "409 Conflict", T(S_ISDIR(st.st_mode) ? L_W_DIR_NOT_EMPTY : L_W_DEL_ERR));
	}
	LOGF_WIFI("usunieto %s\n", path.c_str());
	return send_text(req, "200 OK", "OK");
}


/*
 *  WiFi settings (wifi.cfg)
 */

struct WifiCfg {
	std::string ssid = WIFI_SSID, pass = WIFI_PASSWORD;
	std::string ap_ssid = WIFI_AP_SSID, ap_pass = WIFI_AP_PASSWORD;
};

static WifiCfg read_wifi_cfg()
{
	WifiCfg c;
	FILE * f = fopen(WIFI_CONFIG_FILE, "r");
	if (f == nullptr) return c;
	char line[160];
	while (fgets(line, sizeof(line), f)) {
		std::string l = line;
		while (! l.empty() && (l.back() == '\n' || l.back() == '\r' || l.back() == ' ')) l.pop_back();
		if (l.empty() || l[0] == '#') continue;
		auto eq = l.find('=');
		if (eq == std::string::npos) continue;
		std::string k = l.substr(0, eq), v = l.substr(eq + 1);
		while (! k.empty() && k.back() == ' ') k.pop_back();
		while (! v.empty() && v.front() == ' ') v.erase(0, 1);
		if (k == "ssid") c.ssid = v;
		else if (k == "password") c.pass = v;
		else if (k == "ap_ssid" && ! v.empty()) c.ap_ssid = v;
		else if (k == "ap_password") c.ap_pass = v;
	}
	fclose(f);
	return c;
}

static bool write_wifi_cfg(const WifiCfg & c)
{
	FILE * f = fopen(WIFI_CONFIG_FILE, "w");
	if (f == nullptr) return false;
	fprintf(f, "# WiFi dla RetroBreadbox (zapisane ze strony WWW)\n"
	           "# puste ssid = ESP32 tworzy wlasna siec ap_ssid\n"
	           "ssid = %s\npassword = %s\nap_ssid = %s\nap_password = %s\n",
	        c.ssid.c_str(), c.pass.c_str(), c.ap_ssid.c_str(), c.ap_pass.c_str());
	fclose(f);
	return true;
}

static esp_err_t h_wifi_get(httpd_req_t * req)
{
	WifiCfg c = read_wifi_cfg();
	std::string j = std::string("{\"mode\":\"") + (c.ssid.empty() ? "ap" : "sta") + "\"" +
	                ",\"ssid\":" + json_str(c.ssid) + ",\"pass\":" + json_str(c.pass) +
	                ",\"ap_ssid\":" + json_str(c.ap_ssid) + ",\"ap_pass\":" + json_str(c.ap_pass) +
	                ",\"now\":" + json_str(ESP32_WiFiInfo()) + "}";
	httpd_resp_set_type(req, "application/json");
	httpd_resp_set_hdr(req, "Cache-Control", "no-store");
	return httpd_resp_send(req, j.c_str(), j.size());
}

static std::string form_value(const std::string & body, const char * key)
{
	char val[128];
	if (httpd_query_key_value(body.c_str(), key, val, sizeof(val)) != ESP_OK) return "";
	return url_decode(val);
}

static esp_err_t h_wifi_post(httpd_req_t * req)
{
	if (req->content_len > 1024) {
		return send_text(req, "400 Bad Request", T(L_W_TOO_MUCH));
	}
	std::string body(req->content_len, '\0');
	size_t got = 0;
	while (got < body.size()) {
		int n = httpd_req_recv(req, body.data() + got, body.size() - got);
		if (n == HTTPD_SOCK_ERR_TIMEOUT) continue;
		if (n <= 0) return ESP_FAIL;
		got += n;
	}
	const std::string mode = form_value(body, "mode"), ssid = form_value(body, "ssid"), pass = form_value(body, "pass");
	if (ssid.empty() || ssid.size() > 32) {
		return send_text(req, "400 Bad Request", T(L_W_SSID_LEN));
	}
	if (! pass.empty() && (pass.size() < 8 || pass.size() > 63)) {
		return send_text(req, "400 Bad Request", T(L_W_PASS_LEN));
	}
	WifiCfg c = read_wifi_cfg();
	if (mode == "sta") {
		c.ssid = ssid;
		c.pass = pass;
	} else {
		c.ssid.clear();
		c.pass.clear();
		c.ap_ssid = ssid;
		c.ap_pass = pass;
	}
	if (! write_wifi_cfg(c)) {
		return send_text(req, "500 Internal Server Error", T(L_W_CFG_ERR));
	}
	LOGF_WIFI("nowe ustawienia: %s \"%s\" (dziala po restarcie)\n", mode == "sta" ? "siec" : "AP", ssid.c_str());
	return send_text(req, "200 OK", "OK");
}

static void restart_task(void *)
{
	vTaskDelay(pdMS_TO_TICKS(500));
	esp_restart();
}

static esp_err_t h_restart(httpd_req_t * req)
{
	LOGF_WIFI("restart ze strony WWW\n");
	send_text(req, "200 OK", "OK");
	xTaskCreate(restart_task, "restart", 2048, nullptr, 1, nullptr);
	return ESP_OK;
}

// A closed connection (e.g. phone screen off) releases all web buttons
static void on_close(httpd_handle_t, int sockfd)
{
	ESP32_InputSetVirtual(0);
	ESP32_WebKeys(0);
	close(sockfd);
}

static void start_server()
{
	httpd_config_t cfg = HTTPD_DEFAULT_CONFIG();
	cfg.core_id = 0;
	cfg.task_priority = 2;
	cfg.stack_size = 6144;
	cfg.max_open_sockets = 5;
	cfg.lru_purge_enable = true;
	cfg.close_fn = on_close;
	cfg.recv_wait_timeout = 10;
	cfg.max_uri_handlers = 12;
	cfg.uri_match_fn = httpd_uri_match_wildcard;

	if (httpd_start(&server, &cfg) != ESP_OK) {
		LOGE("wifi", "BLAD: serwer WWW nie wystartowal\n");
		return;
	}
	const httpd_uri_t uris[] = {
		{ .uri = "/ws",          .method = HTTP_GET,  .handler = h_ws,        .user_ctx = nullptr, .is_websocket = true },
		{ .uri = "/api/files",   .method = HTTP_GET,  .handler = h_files,     .user_ctx = nullptr },
		{ .uri = "/api/upload",  .method = HTTP_POST, .handler = h_upload,    .user_ctx = nullptr },
		{ .uri = "/api/run",     .method = HTTP_POST, .handler = h_run,       .user_ctx = nullptr },
		{ .uri = "/api/delete",  .method = HTTP_POST, .handler = h_delete,    .user_ctx = nullptr },
		{ .uri = "/api/ctl",     .method = HTTP_POST, .handler = h_ctl,       .user_ctx = nullptr },
		{ .uri = "/api/shot",    .method = HTTP_POST, .handler = h_shot,      .user_ctx = nullptr },
		{ .uri = "/api/wifi",    .method = HTTP_GET,  .handler = h_wifi_get,  .user_ctx = nullptr },
		{ .uri = "/api/wifi",    .method = HTTP_POST, .handler = h_wifi_post, .user_ctx = nullptr },
		{ .uri = "/api/restart", .method = HTTP_POST, .handler = h_restart,   .user_ctx = nullptr },
		{ .uri = "/*",           .method = HTTP_GET,  .handler = h_root,      .user_ctx = nullptr },	// page: /, /joy1, /pad ...
	};
	for (auto & u : uris) {
		httpd_register_uri_handler(server, &u);
	}
}


/*
 *  WiFi
 */

static void replace_all(std::string & s, const std::string & what, const std::string & with)
{
	for (size_t p = s.find(what); p != std::string::npos; p = s.find(what, p + with.size())) {
		s.replace(p, what.size(), with);
	}
}

void ESP32_WiFiInit()
{
	LOGF_WIFI("init, SRAM wolne %u B (najwiekszy blok %u B)\n",
	       (unsigned) heap_caps_get_free_size(MALLOC_CAP_INTERNAL),
	       (unsigned) heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL));

	page_html = WEB_PAGE;
	replace_all(page_html, "%BKEY%", BTN_B_KEY);
	replace_all(page_html, "%SKEY%", BTN_SELECT_KEY);
	replace_all(page_html, "%TKEY%", BTN_START_KEY);
	replace_all(page_html, "%APPNAME%", APP_NAME);
	replace_all(page_html, "%VERSION%", APP_VERSION);
	replace_all(page_html, "%PADON%", WEB_PAD_ENABLED ? "1" : "0");
	read_ctl_cfg();

	WiFi.persistent(false);
	WiFi.setHostname(WIFI_HOSTNAME);
	WiFi.setAutoReconnect(true);
	// Start the driver now (its tasks and buffers need internal SRAM), connect later
	if (! WiFi.mode(WIFI_STA)) {
		LOGE("wifi", "BLAD: sterownik WiFi nie wystartowal\n");
		wifi_state = WI_ERR;
		return;
	}
	wifi_ok = true;
	start_server();
	LOGF_WIFI("sterownik gotowy, SRAM wolne %u B\n", (unsigned) heap_caps_get_free_size(MALLOC_CAP_INTERNAL));
}

void ESP32_WiFiStart()
{
	if (! wifi_ok) {
		return;
	}
	const WifiCfg cfg = read_wifi_cfg();
	const std::string & ssid = cfg.ssid;
	const std::string & pass = cfg.pass;

	bool connected = false;
	if (! ssid.empty()) {
		LOGF_WIFI("lacze z siecia %s ...\n", ssid.c_str());
		WiFi.begin(ssid.c_str(), pass.c_str());
		for (int i = 0; i < 150 && WiFi.status() != WL_CONNECTED; ++i) {
			delay(100);
		}
		connected = WiFi.status() == WL_CONNECTED;
		if (! connected) {
			LOGE("wifi", "nie udalo sie polaczyc z \"%s\" (status %d) - tworze wlasna siec\n", ssid.c_str(), (int) WiFi.status());
			WiFi.setAutoReconnect(false);
			WiFi.disconnect(false);		// keep the driver running

#ifdef LOG_WIFI
			// Show what the ESP32 can see (2.4 GHz only)
			int n = WiFi.scanNetworks();
			LOGF_WIFI("widoczne sieci 2.4 GHz (%d):\n", n);
			for (int i = 0; i < n; ++i) {
				LOGF_WIFI("  \"%s\"  kanal %d  %d dBm%s\n", WiFi.SSID(i).c_str(), (int) WiFi.channel(i), (int) WiFi.RSSI(i),
				       WiFi.SSID(i) == ssid.c_str() ? "  <- ta siec" : "");
			}
			WiFi.scanDelete();
#endif
		}
	}

	if (connected) {
		snprintf(wifi_detail, sizeof(wifi_detail), "%s, http://%s", ssid.c_str(), WiFi.localIP().toString().c_str());
		wifi_state = WI_STA;
	} else {
		WiFi.mode(WIFI_AP);
		if (! WiFi.softAP(cfg.ap_ssid.c_str(), cfg.ap_pass.empty() ? nullptr : cfg.ap_pass.c_str())) {
			LOGE("wifi", "BLAD: nie moge utworzyc sieci %s\n", cfg.ap_ssid.c_str());
			wifi_state = WI_AP_ERR;
			return;
		}
		snprintf(wifi_detail, sizeof(wifi_detail), "%s, http://%s", cfg.ap_ssid.c_str(), WiFi.softAPIP().toString().c_str());
		wifi_state = WI_AP;
		LOGF_WIFI("siec ESP32: %s, haslo: %s\n", cfg.ap_ssid.c_str(), cfg.ap_pass.empty() ? "(brak - siec otwarta)" : cfg.ap_pass.c_str());
	}
	WiFi.setSleep(false);		// lower latency for the joystick

	if (MDNS.begin(WIFI_HOSTNAME)) {
		MDNS.addService("http", "tcp", 80);
	}

	LOGF_WIFI("%s  (albo http://%s.local)\n", ESP32_WiFiInfo().c_str(), WIFI_HOSTNAME);
	LOGF_WIFI("SRAM wolne: %u B\n", (unsigned) heap_caps_get_free_size(MALLOC_CAP_INTERNAL));
}

std::string ESP32_WiFiInfo()
{
	switch (wifi_state) {
		case WI_ERR:    return T(L_WIFI_ERR);
		case WI_AP_ERR: return T(L_WIFI_AP_ERR);
		case WI_STA:    return wifi_detail;		// "<ssid>, http://<ip>" (no word "network": must fit NAV Info)
		case WI_AP:     return std::string("AP ") + wifi_detail;
		default:        return T(L_WIFI_STARTING);
	}
}

#else

#include <string>
#include "esp32_platform.h"
void ESP32_WiFiInit() {}
void ESP32_WiFiStart() {}
std::string ESP32_WiFiInfo() { return "wylaczone (WIFI_ENABLED 0)"; }

#endif // WIFI_ENABLED
