#include "sysdeps.h"
#include "main.h"
#include "C64.h"
#include "Prefs.h"
#include "Display.h"
#include "esp32_platform.h"
#include "CPUC64.h"
#include "VIC.h"
#include "CIA.h"
#include <vector>
#include <sstream>
Frodo * TheApp = nullptr; C64 * TheC64 = nullptr;
void Frodo::ProcessArgs(int, char **) {}
int Frodo::ReadyToRun() { return 0; }
void * ESP32_AllocSlow(size_t s) { return malloc(s); }
void * ESP32_AllocFast(size_t s) { return malloc(s); }
void ESP32_TypeText(const std::string & t) { printf("[type] %s\n", t.c_str()); }
std::string ESP32_WiFiInfo() { return "test"; }
void ESP32_ROMMissing(const char * w, const char * p) { printf("missing %s\n", w); }
bool ESP32_AudioOpen(int, ESP32_AudioCallback, void *) { return false; }
void ESP32_AudioClose() {}
void ESP32_AudioPause(bool p) {}
static int vol = 9; static bool mute = false;
void ESP32_AudioSetVolume(int v) { vol = v < 0 ? 0 : v > 12 ? 12 : v; }
int ESP32_AudioGetVolume() { return vol; }
void ESP32_AudioSetMute(bool m) { mute = m; printf("[audio] mute=%d\n", m); }
bool ESP32_AudioGetMute() { return mute; }
uint64_t ESP32_StorageTotal() { return 100000000; }
uint64_t ESP32_StorageUsed() { return getenv("FULL") ? 99990000 : 0; }
void ESP32_LCDSetBrightness(int l) { printf("[lcd] brightness %d\n", l); }
void ESP32_LCDViewport(int & x, int & y, int & w, int & h) { w = 320; h = 240; x = 32; y = 16; }
static const uint8_t * last_px = nullptr; static const uint16_t * last_pal = nullptr;
bool ESP32_LCDIdle() { return true; }
void ESP32_DisplayFrame(const uint8_t * p, const uint16_t * pal) { last_px = p; last_pal = pal; }

static char sc(uint8_t c){c&=0x7f; if(!c)return '@'; if(c<=26)return 'A'+c-1; if(c>=0x20&&c<=0x3f)return c; return '.';}
static void print_screen() {
	for (int y = 0; y < 25; ++y) { char l[41]; for (int x=0;x<40;++x) l[x]=sc(TheC64->RAM[0x400+y*40+x]); int n=40; while(n&&l[n-1]==' ')--n; l[n]=0; if(n) printf("  |%s\n", l); }
}
static void dump(const std::string & name) {
	FILE * f = fopen(name.c_str(), "wb"); fprintf(f, "P6 320 240 255\n");
	for (int y = 0; y < 240; ++y) for (int x = 0; x < 320; ++x) {
		uint8_t ix = last_px[(y+16)*DISPLAY_X + x + 32];
		{ int oy0, ow, oh; const uint8_t * o = ESP32_VKbdOverlay(oy0, ow, oh); if (o && y >= oy0 && y < oy0 + oh && o[(y-oy0)*ow + x] != 0xff) ix = o[(y-oy0)*ow + x]; }
		uint16_t c = last_pal[ix]; c = (c>>8)|(c<<8);
		uint8_t rgb[3] = { uint8_t(((c>>11)&31)<<3), uint8_t(((c>>5)&63)<<2), uint8_t((c&31)<<3) }; fwrite(rgb,3,1,f);
	}
	ESP32_VKbdOverlayDone();
	fclose(f); printf("[test] dump %s\n", name.c_str());
}
bool dbg_on=false;
static std::vector<std::string> script; static size_t pc = 0; static int waitn = 0; static long ticks = 0;
static uint32_t parse_mask(const std::string & s) {
	uint32_t m = 0;
	for (char c : s) switch (c) { case 'U': m|=IN_UP; break; case 'D': m|=IN_DOWN; break; case 'L': m|=IN_LEFT; break; case 'R': m|=IN_RIGHT; break;
		case 'A': m|=IN_A; break; case 'B': m|=IN_B; break; case 'S': m|=IN_SELECT; break; case 'T': m|=IN_START; break; case 'M': m|=IN_MENU; break; case 'X': m|=IN_MUTE; break; }
	return m;
}
static void tick() {
	++ticks;
	if (waitn > 0) { --waitn; return; }
	while (pc < script.size()) {
		std::string cmd = script[pc++];
		char op = cmd[0]; std::string arg = cmd.size() > 2 ? cmd.substr(2) : "";
		if (op == 'w') { waitn = atoi(arg.c_str()); return; }
		if (op == 'p') { ESP32_InputSetVirtual(parse_mask(arg)); script.insert(script.begin()+pc, {"w 3", "r", "w 3"}); continue; }
		if (op == 'r') { ESP32_InputSetVirtual(0); continue; }
		if (op == 'd') { dump(arg); continue; }
		if (op == 's') { printf("[test] screen @%ld:\n", ticks); print_screen(); continue; }
		if (op == 'g') { ESP32_NavRequestRun(arg); continue; }
		if (op == 't') { ESP32_InputSetVirtual(parse_mask(arg)); ESP32_InputSetVirtual(0); continue; }
		if (op == 'k') { ESP32_VKbdToggle(); continue; }
		if (op == 'K') { ESP32_WebKeys(strtoull(arg.c_str(), nullptr, 16)); continue; }
		if (op == 'W') { for (auto & ch : arg) if (ch == '|') ch = '\n'; ESP32_WebType(arg); continue; }
		if (op == 'c') { MOS6510State st; TheC64->TheCPU->GetState(&st); printf("[cpu] PC=%04x A=%02x X=%02x Y=%02x SP=%02x P=%02x  $01=%02x  D011=%02x D020=%02x D021=%02x\n", st.pc, st.a, st.x, st.y, st.sp, st.p, TheC64->RAM[1], TheC64->TheCPU->ExtReadByte(0xd011), TheC64->TheCPU->ExtReadByte(0xd020), TheC64->TheCPU->ExtReadByte(0xd021)); for(int i=-8;i<8;i++) printf("%02x ", TheC64->TheCPU->ExtReadByte(st.pc+i)); printf("\n"); { auto *c=TheC64->TheCPU; printf("[cpu2] jammed=%d i=%d basic=%d kernal=%d io=%d  cur:", c->jammed, c->i_flag, c->basic_in, c->kernal_in, c->io_in); for(int i=0;i<8;i++) printf(" %02x", c->read_byte(st.pc+i)); printf("\n"); } continue; }
		if (op == 'm') { unsigned a=strtoul(arg.c_str(),nullptr,16); printf("[mem %04x]", a); for(int i=0;i<32;i++) printf(" %02x", TheC64->RAM[(a+i)&0xffff]); printf("\n"); continue; }
		if (op == 'i') { auto *a=TheC64->TheCIA1; auto *b=TheC64->TheCIA2; auto *v=TheC64->TheVIC; printf("[irq] CIA1 icr=%02x mask=%02x cra=%02x crb=%02x | CIA2 icr=%02x mask=%02x | VIC flag=%02x mask=%02x raster=%d d011=%02x | int_line vic=%d cia=%d\n", a->icr, a->int_mask, a->cra, a->crb, b->icr, b->int_mask, v->irq_flag, v->irq_mask, v->irq_raster, v->ctrl1, TheC64->TheCPU->int_line[0], TheC64->TheCPU->int_line[1]); continue; }
		if (op == 'D') { FILE*f=fopen(arg.c_str(),"wb"); fwrite(TheC64->RAM,1,65536,f); fclose(f); continue; }
		if (op == 'Z') { dbg_on = true; continue; }
		if (op == 'h') { ESP32_InputSetVirtual(parse_mask(arg)); continue; }
		if (op == 'J') { ESP32_InputSetWebJoy(arg[0]-'0', atoi(arg.c_str()+2)); continue; }
		if (op == 'q') { printf("[test] koniec\n"); exit(0); }
	}
}
void dbg_cia(int w, int reg, int byte) { if (!dbg_on) return; MOS6510State st; TheC64->TheCPU->GetState(&st); printf("[cia1] %s reg %d = %02x  pc=%04x mask=%02x tick=%ld\n", w?"W":"R", reg, byte, st.pc, TheC64->TheCIA1->int_mask, ticks); }
void vTaskDelay(int) { tick(); }
void ESP32_FrameDone(int) { tick(); }
int main(int argc, char ** argv) {
	std::stringstream ss(argv[1]); std::string t; while (std::getline(ss, t, ';')) script.push_back(t);
	setup_paths: {
		ROMPaths p; std::string d = ROM_DIR;
		p.BasicROMPath = d + "/basic.bin"; p.KernalROMPath = d + "/kernal.bin"; p.CharROMPath = d + "/char.bin"; p.DriveROMPath = d + "/1541.bin";
		ThePrefs.ROMSetDefs["ESP32"] = p; ThePrefs.ROMSet = "ESP32";
	}
	ThePrefs.LimitSpeed = getenv("LIMIT") != nullptr;	// LIMIT=1: real time, 4 input polls per frame as on the device
	 ThePrefs.CIAIRQHack = getenv("HACK") != nullptr;
	ThePrefs.Emul1541Proc = argc > 2 ? atoi(argv[2]) : 0;
	ESP32_NavLoadSettings();
	ESP32_InputInit();
	TheC64 = new C64; TheC64->Run();
}
