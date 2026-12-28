/*
 *  webpage_ESP32.h - strona WWW (wbudowana w program), uzywa jej wifi_ESP32.cpp
 *
 *  RetroBreadbox - Frodo 4.5 na ESP32-S3
 *  Uklad i dzialanie jak w Esp32C64Emulator (src/webjoy/webjoy_html.h).
 *
 *  Jedna strona z widokami: menu, Joy 1, Joy 2, Pad, Gry, Klawiatura, WiFi. Widoki sa
 *  przelaczane bez przeladowania, wiec pelny ekran zostaje. Adresy /joy1,
 *  /joy2, /pad, /games, /kbd, /wifi otwieraja od razu dany widok.
 *
 *  WebSocket /ws:
 *    "1:bity" / "2:bity"  joystick w porcie 1 / 2 (1 gora, 2 dol, 4 lewo, 8 prawo, 16 fire, 32 = klawisz SPACJA)
 *    "B:maska"            przyciski plytki (bity IN_* z esp32_platform.h)
 *    "t tekst"            pole tekstowe strony Klawiatura: tekst wpisywany klawisz po klawiszu (ASCII, maks. 248 znakow w ramce)
 *    "K:hex"              Klawiatura: maska wcisnietych klawiszy C64 (bit = kod 0..63, 16 cyfr hex)
 *    "R"                  RESTORE,  "V" = klawiatura na LCD wlacz / wylacz
 *  Joy 1 / Joy 2 steruja tez menu NAV (kierunki + FIRE = A), przycisk NAVIGATION wysyla "B:256" (MENU).
 *  Kazda z tych stron ma galke albo krzyzak, strone ustawien (/joy1/set, /joy2/set, /pad/set) i ikone
 *  aparatu = print screen gry (POST /api/shot).
 *  Na gorze Joy 1 / Joy 2 / Pad sa skroty do przelaczania miedzy tymi stronami.
 *
 *  %BKEY% %SKEY% %TKEY% - nazwy klawiszy C64 pod B / SELECT / START (board_config.h)
 *  %APPNAME% %VERSION%  - nazwa i wersja programu (version_ESP32.h)
 *  %PADON%              - WEB_PAD_ENABLED (board_config.h)
 *  %CTLJSON%            - ustawienia stron Joy 1 / Joy 2 / Pad z web.cfg (wstawia serwer)
 *  %LANG% %LANGJSON%    - jezyk z NAV i napisy WWW(...) z lang_xx.h (wstawia serwer)
 *  Napisy: element z data-t="klucz" dostaje L.klucz, w JS t('klucz').
 */

#ifndef WEBPAGE_ESP32_H
#define WEBPAGE_ESP32_H

static const char WEB_PAGE[] = R"HTML(<!doctype html>
<html lang="%LANG%"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no,viewport-fit=cover">
<meta name="mobile-web-app-capable" content="yes"><meta name="apple-mobile-web-app-capable" content="yes">
<title>%APPNAME%</title>
<style>
*{box-sizing:border-box}
html,body{margin:0;height:100%;overflow:hidden;touch-action:none;user-select:none;-webkit-user-select:none;
-webkit-touch-callout:none;-webkit-tap-highlight-color:transparent}
body{background:#40318d;color:#a5a5ff;font-family:monospace;display:flex;flex-direction:column;
height:100vh;height:100dvh;padding:env(safe-area-inset-top) env(safe-area-inset-right) env(safe-area-inset-bottom) env(safe-area-inset-left)}
header{display:flex;align-items:center;gap:8px;padding:4px 10px;font-size:15px;flex:0 0 auto}
header b{flex:1;text-align:center}
header button{color:#a5a5ff;background:#2b2160;border:2px solid #7869c4;border-radius:8px;
font:bold 15px monospace;padding:6px 10px;touch-action:manipulation}
#st{font-size:12px;min-width:50px;text-align:right}
header button{white-space:nowrap}
@media (max-width:820px){header{gap:5px;padding:4px 6px}header button{font-size:12px;padding:5px 6px}#st{min-width:0}}
#st.on{color:#7f7}
body.menu #back,body.menu #setBtn,body.wifi #setBtn,body.games #setBtn,body.kbd #setBtn,body.set #setBtn{visibility:hidden}
#shotBtn{display:none}
#fs svg{display:block;width:1.3em;height:1.3em;fill:none;stroke:currentColor;stroke-width:2}
body.joy #shotBtn,body.pad #shotBtn{display:block}
@media (orientation:portrait){header,#tabs{gap:3px}header button{padding:5px 4px}#fs svg{width:1em;height:1em}header #st{font-size:0}#st::before{content:"\25CF";font-size:12px}}		/* pionowo brakuje miejsca */
#tabs{display:none;gap:6px;flex:1;justify-content:center}
body.ctl #tabs{display:flex}
body.ctl #title{display:none}
#tabs button.cur{background:#a5a5ff;color:#40318d}
#hint{display:none;text-align:center;font-size:13px;padding:2px}
.view{display:none;flex:1;min-height:0}
main.view{align-items:center;justify-content:space-between;padding:2vmin 4vmin;gap:3vmin;width:100%;max-width:1200px;margin:0 auto}
main.view.show{display:flex}
main.swap{flex-direction:row-reverse}
@media (orientation:portrait){
  body:not(.menu):not(.wifi):not(.games):not(.set) #hint{display:block}
  main.view{flex-direction:column-reverse;justify-content:space-around}
  main.swap{flex-direction:column}
}
/* ---- menu ---- */
#vMenu.show{display:flex;flex-direction:column;align-items:center;gap:4vmin;padding:16px;overflow:auto;touch-action:pan-y}
/* srodek przez margin: justify-content:center ucinalo gore na niskim ekranie */
#vMenu>:first-child{margin-top:auto}
#vMenu nav{display:flex;flex-wrap:wrap;justify-content:center;gap:4vmin;width:100%}
#vMenu nav button{display:flex;align-items:center;justify-content:center;flex:1 1 0;min-width:140px;max-width:320px;
height:clamp(80px,30vmin,180px);font:bold clamp(22px,7vmin,40px) monospace;color:#40318d;background:#a5a5ff;border:none;border-radius:16px}
#vMenu nav button:active{background:#fff}
#vMenu nav button.long{font-size:clamp(16px,4.6vmin,30px)}
#vMenu p{margin:0 0 auto;font-size:14px;text-align:center}
#vMenu nav button.small{flex:0 1 auto;min-width:140px;height:clamp(44px,12vmin,64px);font-size:clamp(16px,4.5vmin,24px);background:#7869c4;color:#fff}
@media (orientation:landscape) and (max-height:430px){#vMenu nav{gap:2vmin}#vMenu nav button{min-width:110px}}
/* ---- Gry ---- */
#vGames.show{display:block;overflow:auto;touch-action:pan-y}
#vGames>div{max-width:760px;margin:0 auto;padding:8px 12px 24px;display:flex;flex-direction:column;gap:10px;font-size:15px}
#gBar{display:flex;gap:8px;align-items:center;flex-wrap:wrap}
#gBar button,#gList button{font:bold 15px monospace;padding:10px 14px;border:none;border-radius:10px;color:#40318d;background:#a5a5ff;touch-action:manipulation}
#gBar button:disabled{opacity:.4}
#gPath{flex:1;min-width:120px;word-break:break-all;user-select:text;-webkit-user-select:text}
#gList{list-style:none;margin:0;padding:0;border:2px solid #7869c4;border-radius:10px}
#gList li{display:flex;align-items:center;gap:10px;padding:6px 10px;border-top:1px solid #7869c4}
#gList li:first-child{border-top:none}
#gList .n{flex:1;min-width:0;word-break:break-all}
#gList .d .n{cursor:pointer;color:#ffe;font-weight:bold;padding:6px 0}
#gList .s{opacity:.75;white-space:nowrap;font-size:13px}
#gList button.run{background:#60c060;color:#000}
#gList button.del{background:#c04040;color:#fff;padding:8px 12px}
#gList .empty{justify-content:center;opacity:.7;padding:14px}
#gMsg{min-height:1.2em}
#gProg{width:100%;height:14px;display:none;accent-color:#a5a5ff}
/* ---- WiFi ---- */
#vWifi.show{display:block;overflow:auto;touch-action:pan-y;user-select:text;-webkit-user-select:text}
#vWifi form{max-width:460px;margin:0 auto;padding:8px 16px 24px;display:flex;flex-direction:column;gap:12px;font-size:16px}
#vWifi fieldset{border:2px solid #7869c4;border-radius:10px;padding:8px 12px;display:flex;flex-direction:column;gap:8px}
#vWifi label{display:flex;align-items:center;gap:8px}
#vWifi input[type=text],#vWifi input[type=password]{width:100%;font:16px monospace;padding:10px;border-radius:8px;border:2px solid #7869c4;background:#2b2160;color:#fff}
#vWifi input[type=radio],#vWifi input[type=checkbox]{width:20px;height:20px;accent-color:#a5a5ff}
#vWifi .row{display:flex;gap:10px;flex-wrap:wrap}
#vWifi .row button{flex:1;min-width:140px;font:bold 17px monospace;padding:12px;border:none;border-radius:10px;color:#40318d;background:#a5a5ff}
#vWifi .row button.warn{background:#c04040;color:#fff}
#vWifi small{opacity:.8}
#wMsg{min-height:1.4em;font-weight:bold}
#wMsg.err{color:#ff8080}#wMsg.ok{color:#7f7}
/* ---- ustawienia kontrolera ---- */
#vSet.show{display:block;overflow:auto;touch-action:pan-y}
#vSet>div{max-width:460px;margin:0 auto;padding:8px 16px 24px;display:flex;flex-direction:column;gap:14px;font-size:17px}
#vSet fieldset{border:2px solid #7869c4;border-radius:10px;padding:8px 12px;display:flex;flex-direction:column;gap:10px}
#vSet label{display:flex;align-items:center;gap:10px}
#vSet input{width:22px;height:22px;accent-color:#a5a5ff}
#vSet button{font:bold 17px monospace;padding:12px;border:none;border-radius:10px;color:#40318d;background:#a5a5ff;touch-action:manipulation}
#sMsg{min-height:1.4em;font-weight:bold}
/* ---- okladka: napis i pytanie, nie zaslania galki ani FIRE ---- */
#shot{display:none;position:fixed;left:50%;top:48px;transform:translateX(-50%);z-index:9;max-width:min(80vw,340px);padding:10px;
flex-direction:column;align-items:center;gap:8px;text-align:center;font-size:14px;background:#2b2160;color:#fff;border:2px solid #a5a5ff;border-radius:12px;pointer-events:none}
#shot.show{display:flex}
#shot.ask{pointer-events:auto}
#shot div{display:none;gap:10px}
#shot.ask div{display:flex}
#shot span{word-break:break-word}
#shot button{font:bold 15px monospace;padding:10px 14px;border:none;border-radius:10px;color:#40318d;background:#a5a5ff;touch-action:manipulation}
/* ---- galka albo krzyzak (klasa analog) ---- */
main.analog .dp,main:not(.analog) .stick{display:none}
.dp{flex:0 0 auto;display:grid;grid-template-columns:repeat(3,var(--s));grid-template-rows:repeat(3,var(--s));gap:1vmin;touch-action:none}
.dp i{display:flex;align-items:center;justify-content:center;font:bold calc(var(--s) * .4) monospace;color:#40318d;background:#a5a5ff;border-radius:12px;pointer-events:none}
.dp i.on{background:#fff;transform:scale(.95)}
#jDp{--s:min(23vmin,14.5vw,140px)}
/* ---- joystick ---- */
.stick{position:relative;flex:0 0 auto;width:min(72vmin,46vw,440px);height:min(72vmin,46vw,440px);border-radius:50%;
background:radial-gradient(circle,#352a78 0,#2b2160 70%);border:4px solid #7869c4;touch-action:none}
.stick::before,.stick::after{content:"";position:absolute;background:#7869c4;opacity:.35}
.stick::before{left:50%;top:8%;bottom:8%;width:3px;margin-left:-1px}
.stick::after{top:50%;left:8%;right:8%;height:3px;margin-top:-1px}
.stick b{position:absolute;left:50%;top:50%;width:38%;height:38%;transform:translate(-50%,-50%);border-radius:50%;
background:#a5a5ff;box-shadow:0 4px 10px #0008;touch-action:none;z-index:1}
#fire{flex:0 0 auto;width:min(56vmin,34vw,300px);height:min(56vmin,34vw,300px);border-radius:50%;border:4px solid #ffaaaa;
background:#c04040;color:#fff;font:bold clamp(18px,7vmin,34px) monospace;touch-action:none}
#fire.on{background:#ff6060;transform:scale(.96)}
#jmid{flex:0 1 auto;display:flex;flex-direction:column;gap:4vmin;align-items:center}
#jmid button{width:min(18vw,150px);height:min(14vmin,64px);font:bold clamp(14px,4.5vmin,22px) monospace;color:#40318d;
background:#a5a5ff;border:none;border-radius:12px;touch-action:none}
#jmid button small{display:block;font-size:.6em;font-weight:normal}
#jmid button.on{background:#fff;transform:scale(.95)}
#jmid button.txt{background:#7869c4;color:#fff}
@media (orientation:portrait){#jmid{flex-direction:row;flex-wrap:wrap;justify-content:center;gap:2vmin}#jmid button{width:min(29vw,150px);padding:0 4px;font-size:clamp(13px,4vmin,22px)}}
@media (orientation:portrait){#base{width:min(80vw,42vh);height:min(80vw,42vh)}#jDp{--s:min(25vw,13vh)}#fire{width:min(50vw,28vh);height:min(50vw,28vh)}}
/* ---- pad ---- */
button[data-b]{touch-action:none;font:bold clamp(13px,4vmin,20px) monospace;color:#40318d;background:#a5a5ff;
border:none;border-radius:12px;padding:0;line-height:1.1}
button[data-b] small{display:block;font-size:.6em;font-weight:normal}
button[data-b].on{background:#fff;transform:scale(.95)}
#pad{--s:min(22vmin,10.5vw,120px)}
#pBase{width:min(68vmin,33vw,370px);height:min(68vmin,33vw,370px)}
#mid{flex:1;display:flex;flex-direction:column;align-items:center;justify-content:center;gap:4vmin;min-width:0}
#mid div{display:flex;gap:2vmin}
#mid button{width:min(12vw,130px);height:min(12vmin,56px)}
@media (orientation:landscape){#mid #pNav{width:auto;min-width:min(12vw,130px);padding:0 6px}}
#mid button.txt{width:auto;padding:0 14px;white-space:nowrap;background:#7869c4;color:#fff;font:bold clamp(13px,4vmin,18px) monospace;border:none;border-radius:12px}
#ab{flex:0 0 auto;position:relative;--s:min(26vmin,12vw,140px);width:calc(var(--s) * 2.1);height:calc(var(--s) * 1.7)}
#ab button{position:absolute;width:var(--s);height:var(--s);border-radius:50%;background:#c04040;color:#fff;font-size:calc(var(--s) * .3)}
#ab button.on{background:#ff6060}
#bB{left:0;bottom:0}#bA{right:0;top:0}
/* ---- klawiatura C64 ---- */
#vKbd.show{display:flex;flex-direction:column;align-items:center;justify-content:center;padding:1vmin;
--u:min(calc((100vw - 4vmin) / 21),calc((100dvh - 158px) / 5.6))}
#kbForm{display:flex;gap:8px;align-items:center;width:100%;max-width:760px;margin-bottom:1.2vmin;font-size:14px}
#kbText{flex:1;min-width:0;height:38px;resize:none;font:16px monospace;padding:7px 10px;border-radius:8px;border:2px solid #7869c4;background:#2b2160;color:#fff;touch-action:auto;user-select:text;-webkit-user-select:text}
#kbForm label{display:flex;align-items:center;gap:5px;white-space:nowrap}
#kbForm input{width:20px;height:20px;margin:0;accent-color:#a5a5ff}
#vKbd #kbSend{height:38px;padding:0 14px;background:#a5a5ff;color:#40318d;font:bold 15px monospace;box-shadow:none;border-radius:8px;touch-action:manipulation}
#kb{display:flex;gap:calc(var(--u) * .4)}
#kbMain,#kbF{display:flex;flex-direction:column;gap:calc(var(--u) * .1)}
#kbF{justify-content:flex-start}
.kr{display:flex;gap:calc(var(--u) * .08);justify-content:flex-start}
.kr.sp{justify-content:center}
#vKbd button{touch-action:none;height:calc(var(--u) * .95);padding:0;border:none;border-radius:calc(var(--u) * .12);
background:#4a3b2f;color:#f0e8d8;box-shadow:inset 0 -3px 0 #2a2018;font:bold calc(var(--u) * .36) monospace;
line-height:1;display:flex;flex-direction:column;align-items:center;justify-content:center;overflow:hidden}
#vKbd button small{font-size:.62em;font-weight:normal;opacity:.75;min-height:1em}
#vKbd button.f{background:#b8732f;color:#fff;box-shadow:inset 0 -3px 0 #7a4a1c}
#vKbd button.on{background:#fff;color:#40318d;box-shadow:none}
#vKbd button.lat{background:#a5a5ff;color:#40318d}
#kbBar{display:flex;gap:2vmin;margin-top:1.2vmin;align-items:center}
#kbBar button{white-space:nowrap;height:auto;padding:8px 14px;background:#7869c4;color:#fff;font:bold 15px monospace;box-shadow:none}
#kbBar span{font-size:12px;opacity:.8}
@media (orientation:portrait){#pad{--s:min(20vw,11vh)}#pBase{width:min(62vw,34vh);height:min(62vw,34vh)}#ab{--s:min(24vw,13vh)}#mid{flex:0 0 auto}#mid button{width:min(30vw,130px)}}
</style></head><body class="menu">
<header><button id="back">&lt; menu</button><button id="setBtn"></button><b id="title">%APPNAME%</b>
<span id="tabs"><button data-go="joy1" id="tJoy1">JOY 1</button><button data-go="joy2" id="tJoy2">JOY 2</button><button data-go="pad" id="tPad">PAD</button><button data-go="kbd" id="tKbd" data-t="kbd"></button></span>
<button id="shotBtn" aria-label="screenshot">&#128247;</button><button id="fs"></button><span id="st">...</span></header>
<div id="hint" data-t="hint"></div>

<div id="vMenu" class="view show">
<nav>
<button data-go="joy1">JOY 1</button>
<button data-go="joy2">JOY 2</button>
<button data-go="pad">PAD</button>
<button data-go="games" data-t="games"></button>
<button data-go="kbd" data-t="kbd" class="long"></button>
</nav>
<nav><button class="small" data-go="wifi">&#9881; WIFI</button></nav>
<p><span data-t="menuHelp"></span><br><small id="ver"><span data-t="version"></span> %VERSION%</small></p>
</div>

<main id="vJoy" class="view"><button id="fire">FIRE</button>
<div id="jmid"><button id="jNav">NAVIGATION<small data-t="navSmall"></small></button><button id="jSpace"><span data-t="space"></span><small data-t="spaceSmall"></small></button><button id="jVk" class="txt" data-t="vkBtn"></button>
<button class="txt dirBtn"></button></div>
<div class="stick" id="base"><b></b></div>
<div class="dp" id="jDp"><u></u><i>&#9650;</i><u></u><i>&#9664;</i><u></u><i>&#9654;</i><u></u><i>&#9660;</i></div></main>

<main id="vPad" class="view">
<div class="stick" id="pBase"><b></b></div>
<div class="dp" id="pad"><u></u><i>&#9650;</i><u></u><i>&#9664;</i><u></u><i>&#9654;</i><u></u><i>&#9660;</i></div>
<div id="mid">
<div><button data-b="8" id="pNav">NAVIGATION<small data-t="navSmall"></small></button><button data-b="9">MUTE</button></div>
<div><button data-b="6">SELECT<small>%SKEY%</small></button><button data-b="7">START<small>%TKEY%</small></button></div>
<div><button class="txt" id="pVk" data-t="vkBtn"></button></div>
<div><button class="txt dirBtn"></button></div>
</div>
<div id="ab"><button id="bB" data-b="5">B<small>%BKEY%</small></button><button id="bA" data-b="4">A<small>FIRE</small></button></div>
</main>

<div id="vKbd" class="view">
<form id="kbForm" autocomplete="off"><textarea id="kbText" rows="1" maxlength="4000" autocapitalize="off" autocorrect="off" spellcheck="false"></textarea>
<label><input type="checkbox" id="kbRet">+ RETURN</label><button id="kbSend" data-t="kbSend"></button></form>
<div id="kb"><div id="kbMain"></div><div id="kbF"></div></div>
<div id="kbBar"><button id="kbVk">&#9000; LCD</button><span data-t="kbHelp"></span></div>
</div>

<div id="vGames" class="view"><div>
<div id="gBar"><button id="gUp" data-t="gUp"></button><span id="gPath">/</span>
<button id="gRef" data-t="gRef"></button><button id="gAdd" data-t="gAdd"></button></div>
<input type="file" id="gFile" multiple hidden>
<progress id="gProg" max="100" value="0"></progress>
<div id="gMsg"></div>
<ul id="gList"></ul>
<small id="gFree"></small>
<small data-t="gHelp"></small>
</div></div>

<div id="vSet" class="view"><div>
<fieldset><legend data-t="setDirs"></legend>
<label><input type="radio" name="dirs" value="1"> <span data-t="stick"></span></label>
<label><input type="radio" name="dirs" value="0"> <span data-t="cross"></span></label>
</fieldset>
<label><input type="checkbox" id="sSwap"> <span data-t="swap"></span></label>
<button id="sSave" data-t="remember"></button>
<div id="sMsg"></div>
</div></div>

<div id="shot"><span></span><div><button id="shYes" data-t="shotYes"></button><button id="shNo" data-t="shotNo"></button></div></div>

<div id="vWifi" class="view">
<form id="wForm" autocomplete="off">
<fieldset><legend data-t="wMode"></legend>
<label><input type="radio" name="mode" value="ap" checked> <span data-t="wModeAp"></span></label>
<label><input type="radio" name="mode" value="sta"> <span data-t="wModeSta"></span></label>
</fieldset>
<label for="wSsid" data-t="wSsid"></label>
<input type="text" id="wSsid" maxlength="32" required>
<label for="wPass" data-t="wPass"></label>
<input type="password" id="wPass" maxlength="63">
<label><input type="checkbox" id="wShow"> <span data-t="wShow"></span></label>
<div id="wMsg"></div>
<div class="row"><button type="submit" data-t="wSave"></button><button type="button" class="warn" id="wRestart" data-t="wRestart"></button></div>
<small id="wNow"></small>
<small data-t="wHelp"></small>
</form>
</div>

<script>
// ---- jezyk (z NAV): napisy WWW(...) z lang_xx.h ----
const L=%LANGJSON%;
const t=k=>L[k]!==undefined?L[k]:k;
const tt=k=>{const d=document.createElement('textarea');d.innerHTML=t(k);return d.value;};	// bez znacznikow HTML (prompt, confirm)
document.querySelectorAll('[data-t]').forEach(e=>e.innerHTML=t(e.dataset.t));
const PADON=%PADON%;	// 0 = strona PAD ukryta (WEB_PAD_ENABLED w board_config.h)
if(!PADON){
  document.querySelectorAll('[data-go=pad]').forEach(e=>e.remove());
  const h=document.querySelector('[data-t=menuHelp]');h.innerHTML=t('menuHelp').replace(/, Pad = [^)]*\)/,'');	// opis bez PAD
}
const UP=1,DOWN=2,LEFT=4,RIGHT=8,FIRE=16;
let view='menu',port=2;
let dirBits=0,fireBit=0,keyBits=0,mask=0,padKeys=0,padDir=0,spaceBit=0;const SPACE=32;
let kbDown=new Set(),kbLatch=new Set(),kbLock=false;
let ctl='joy2';			// kontroler na ekranie albo ten, ktorego ustawienia sa otwarte
const C=%CTLJSON%;	// ustawienia {joy1:{swap,analog},joy2:...,pad:...}
const $=id=>document.getElementById(id);
const st=$('st');

// ---- polaczenie ----
let ws=null,sent=null;
function connect(){
  ws=new WebSocket('ws://'+location.host+'/ws');
  ws.onopen=()=>{st.textContent='online';st.className='on';sent=null;send(true);};
  ws.onclose=()=>{st.textContent='offline';st.className='';setTimeout(connect,1000);};
  ws.onerror=()=>ws.close();
}
function msg(){
  if(view==='joy')return port+':'+(dirBits|fireBit|keyBits|spaceBit);
  if(view==='pad')return 'B:'+(mask|padKeys|padDir);
  if(view==='kbd')return 'K:'+kbHex();
  return null;
}
function active(){return view==='joy'?(dirBits|fireBit|keyBits|spaceBit)!==0:view==='pad'?(mask|padKeys|padDir)!==0:view==='kbd'?kbHex()!=='0000000000000000':false;}
function send(force){
  const m=msg();
  if(m&&ws&&ws.readyState===1&&(force||m!==sent)){ws.send(m);sent=m;}
}
// keep alive: urzadzenie puszcza wszystko, gdy przez 1.5 s nic nie przyjdzie
setInterval(()=>{if(active())send(true);},250);
function buzz(){if(navigator.vibrate)navigator.vibrate(12);}

// ---- widoki (bez przeladowania strony, pelny ekran zostaje) ----
function show(name,push){
  releaseAll();shotHide();
  if(!PADON&&name.startsWith('pad'))name='';
  const set=/^(joy1|joy2|pad)\/set$/.exec(name);
  let id='vMenu',title='%APPNAME%';
  if(set){view='set';ctl=set[1];id='vSet';title=ctlName()+' - '+tt('settings');setFill();}
  else if(name==='joy1'||name==='joy2'){view='joy';port=name==='joy1'?1:2;id='vJoy';title='JOY '+port;}
  else if(name==='pad'){view='pad';id='vPad';title='PAD';}
  else if(name==='wifi'){view='wifi';id='vWifi';title='WIFI';wifiLoad();}
  else if(name==='kbd'){view='kbd';id='vKbd';title=tt('kbd');}
  else if(name==='games'){view='games';id='vGames';title=tt('games');gLoad();}
  else{view='menu';name='';}
  document.querySelectorAll('.view').forEach(v=>v.classList.toggle('show',v.id===id));
  document.body.classList.toggle('menu',view==='menu');
  document.body.classList.toggle('wifi',view==='wifi');
  document.body.classList.toggle('games',view==='games');
  document.body.classList.toggle('kbd',view==='kbd');
  if(view==='joy'||view==='pad'){ctl=name;ctlApply();}
  $('back').textContent='< '+(view==='set'?ctlName():'menu');
  document.body.classList.toggle('set',view==='set');
  document.body.classList.toggle('joy',view==='joy');
  document.body.classList.toggle('pad',view==='pad');
  document.body.classList.toggle('ctl',view==='joy'||view==='pad'||view==='kbd');
  $('tJoy1').classList.toggle('cur',view==='joy'&&port===1);
  $('tJoy2').classList.toggle('cur',view==='joy'&&port===2);
  if(PADON)$('tPad').classList.toggle('cur',view==='pad');
  $('tKbd').classList.toggle('cur',view==='kbd');
  $('title').textContent=title;
  document.title=view==='menu'?title:'%APPNAME% '+title;
  sent=null;
  if(push)history.pushState(null,'','/'+name);
}
document.querySelectorAll('[data-go]').forEach(b=>b.onclick=()=>show(b.dataset.go,true));
$('back').onclick=()=>show(view==='set'?ctl:'',true);
addEventListener('popstate',()=>show(location.pathname.replace('/',''),false));
$('setBtn').onclick=()=>show(ctl+'/set',true);

// ---- ustawienia kontrolera: dzialaja od razu, "Zapamietaj" zapisuje je na urzadzeniu (web.cfg) ----
function ctlName(){return {joy1:'JOY 1',joy2:'JOY 2',pad:'PAD'}[ctl];}
function ctlApply(){
  const m=$(ctl==='pad'?'vPad':'vJoy'),c=C[ctl];
  m.classList.toggle('swap',!!c.swap);m.classList.toggle('analog',!!c.analog);
  m.querySelector('.dirBtn').innerHTML=t(c.analog?'cross':'stick');	// napis = na co zmieni
}
document.querySelectorAll('.dirBtn').forEach(b=>b.onclick=()=>{releaseAll();C[ctl].analog=C[ctl].analog?0:1;ctlApply();});
function sSay(m,err){$('sMsg').textContent=m;$('sMsg').style.color=err?'#f88':'#7f7';}
function setFill(){
  document.querySelector('input[name=dirs][value="'+(C[ctl].analog?1:0)+'"]').checked=true;
  $('sSwap').checked=!!C[ctl].swap;sSay('');
}
document.querySelectorAll('input[name=dirs]').forEach(r=>r.onchange=()=>{C[ctl].analog=+r.value;sSay('');});
$('sSwap').onchange=e=>{C[ctl].swap=e.target.checked?1:0;sSay('');};
$('sSave').onclick=async()=>{
  try{
    const r=await fetch('/api/ctl?c='+ctl+'&swap='+C[ctl].swap+'&analog='+C[ctl].analog,{method:'POST'});
    sSay(r.ok?tt('remembered'):await r.text(),!r.ok);
  }catch(e){sSay(tt('wConnErr'),true);}
};

// ---- okladka gry (print screen) ----
let shBusy=false,shTimer=0;
function shotHide(){clearTimeout(shTimer);$('shot').className='';}
function shotShow(text,ask){
  const s=$('shot');
  clearTimeout(shTimer);
  s.querySelector('span').textContent=text;
  s.className=ask?'show ask':'show';
  if(!ask)shTimer=setTimeout(shotHide,2000);
}
async function shot(force){
  if(shBusy)return;
  shBusy=true;shotHide();
  try{
    const r=await fetch('/api/shot?force='+(force?1:0),{method:'POST'});
    if(r.ok)shotShow(tt('shotSaved'));
    else if(r.status===409)shotShow(tt('shotBasic'),true);
    else shotShow(await r.text());
  }catch(e){shotShow(tt('wConnErr'));}
  shBusy=false;
}
$('shotBtn').onclick=()=>{buzz();shot(false);};
$('shYes').onclick=()=>shot(true);$('shNo').onclick=shotHide;

// ---- pelny ekran + orientacja pozioma (Android) ----
const fs=$('fs'),de=document.documentElement;
const isFs=()=>!!(document.fullscreenElement||document.webkitFullscreenElement);
if(!(de.requestFullscreen||de.webkitRequestFullscreen))fs.style.display='none';
{ // przycisk ustawien: sama ikona, napis tylko jako podpowiedz
  const b=$('setBtn');b.innerHTML=t('settings');
  const [ic,...txt]=b.textContent.split(' ');
  b.textContent=ic;b.title=txt.join(' ');b.setAttribute('aria-label',b.title);
}
// ikona: rogi na zewnatrz = wlacz, rogi do srodka = wylacz; napis tylko jako podpowiedz
function fsLabel(){
  const on=isFs(),s=t(on?'fsExit':'fs');
  fs.innerHTML='<svg viewBox="0 0 16 16"><path d="'+(on?'M6 1v5H1M10 1v5h5M6 15v-5H1M10 15v-5h5':'M1 6V1h5M15 6V1h-5M1 10v5h5M15 10v5h-5')+'"/></svg>';
  fs.title=s;fs.setAttribute('aria-label',s);
}
fsLabel();
document.addEventListener('fullscreenchange',fsLabel);
document.addEventListener('webkitfullscreenchange',fsLabel);
fs.onclick=async()=>{
  try{
    if(isFs())(document.exitFullscreen||document.webkitExitFullscreen).call(document);
    else{
      await (de.requestFullscreen||de.webkitRequestFullscreen).call(de);
      if(screen.orientation&&screen.orientation.lock)screen.orientation.lock('landscape').catch(()=>{});
    }
  }catch(e){}
};

// ---- galka i krzyzak: 8 kierunkow, set(bity) ----
function stick(base,set){
  const knob=base.querySelector('b');
  let id=null,old=0;
  const off=()=>{id=null;old=0;knob.style.transform='';set(0);};
  const move=e=>{
    const r=base.getBoundingClientRect();
    const R=r.width/2;
    let dx=e.clientX-(r.left+R),dy=e.clientY-(r.top+R);
    const d=Math.hypot(dx,dy),max=R*0.62;
    if(d>max){dx=dx*max/d;dy=dy*max/d;}
    knob.style.transform='translate(calc(-50% + '+dx+'px),calc(-50% + '+dy+'px))';
    let b=0;
    if(d>R*0.22){
      const a=Math.atan2(-dy,dx)*180/Math.PI;          // 0 = prawo, 90 = gora
      const s=Math.round(((a+360)%360)/45)%8;           // 8 sektorow po 45 stopni
      b=[RIGHT,UP|RIGHT,UP,UP|LEFT,LEFT,DOWN|LEFT,DOWN,DOWN|RIGHT][s];
    }
    if(b!==old&&b)buzz();
    old=b;set(b);
  };
  base.addEventListener('pointerdown',e=>{id=e.pointerId;base.setPointerCapture(id);move(e);e.preventDefault();});
  base.addEventListener('pointermove',e=>{if(e.pointerId===id)move(e);});
  ['pointerup','pointercancel'].forEach(n=>base.addEventListener(n,e=>{if(e.pointerId===id)off();}));
  return off;
}
// Krzyzak 3x3: rogi = na skos, palec mozna przesuwac bez odrywania, dwa palce sie sumuja
function cross(el,set){
  const arrows=[...el.querySelectorAll('i')],fingers=new Map();
  let old=0;
  const upd=()=>{
    let b=0;fingers.forEach(v=>b|=v);
    if(b&~old)buzz();
    old=b;arrows.forEach((a,i)=>a.classList.toggle('on',!!(b&[UP,LEFT,RIGHT,DOWN][i])));set(b);
  };
  const move=e=>{
    const r=el.getBoundingClientRect(),x=(e.clientX-r.left)/r.width,y=(e.clientY-r.top)/r.height;
    fingers.set(e.pointerId,(x<1/3?LEFT:x>2/3?RIGHT:0)|(y<1/3?UP:y>2/3?DOWN:0));upd();
  };
  el.addEventListener('pointerdown',e=>{el.setPointerCapture(e.pointerId);move(e);e.preventDefault();});
  el.addEventListener('pointermove',e=>{if(fingers.has(e.pointerId))move(e);});
  ['pointerup','pointercancel'].forEach(n=>el.addEventListener(n,e=>{fingers.delete(e.pointerId);upd();}));
  return()=>{fingers.clear();upd();};
}
const joySet=b=>{dirBits=b;send();},padSet=b=>{padDir=b;send();};		// bity kierunkow sa takie same jak IN_*
const dirsOff=[stick($('base'),joySet),cross($('jDp'),joySet),stick($('pBase'),padSet),cross($('pad'),padSet)];

// ---- fire ----
const fire=$('fire');
function setFire(on){if(on&&!fireBit)buzz();fireBit=on?FIRE:0;fire.classList.toggle('on',on);send();}
fire.addEventListener('pointerdown',e=>{fire.setPointerCapture(e.pointerId);setFire(true);e.preventDefault();});
fire.addEventListener('pointerup',()=>setFire(false));
fire.addEventListener('pointercancel',()=>setFire(false));

// ---- Joy: NAV (przycisk MENU urzadzenia) i SPACJA ----
const jNav=$('jNav'),jSpace=$('jSpace');
let navOn=false;
function setNav(on){
  if(on===navOn)return;
  navOn=on;jNav.classList.toggle('on',on);if(on)buzz();
  if(ws&&ws.readyState===1)ws.send('B:'+(on?256:0));
}
jNav.addEventListener('pointerdown',e=>{jNav.setPointerCapture(e.pointerId);setNav(true);e.preventDefault();});
jNav.addEventListener('pointerup',()=>setNav(false));
jNav.addEventListener('pointercancel',()=>setNav(false));
function setSpace(on){if(on&&!spaceBit)buzz();spaceBit=on?SPACE:0;jSpace.classList.toggle('on',on);send();}
jSpace.addEventListener('pointerdown',e=>{jSpace.setPointerCapture(e.pointerId);setSpace(true);e.preventDefault();});
jSpace.addEventListener('pointerup',()=>setSpace(false));
jSpace.addEventListener('pointercancel',()=>setSpace(false));

// ---- klawiatura C64 (strona) ----
// [napis, kod klawisza C64 (-1 RESTORE, -2 SHIFT LOCK), napis gorny, szerokosc, klasa]
const KB=[
 [['&#8592;',57],['1',56,'!'],['2',59,'"'],['3',8,'#'],['4',11,'$'],['5',16,'%'],['6',19,'&amp;'],['7',24,"'"],['8',27,'('],['9',32,')'],['0',35],['+',40],['-',43],['&#163;',48],['HOME',51,'CLR',1.6],['DEL',0,'INST',1.6]],
 [['CTRL',58,'',2.1],['Q',62],['W',9],['E',14],['R',17],['T',22],['Y',25],['U',30],['I',33],['O',38],['P',41],['@',46],['*',49],['&#8593;',54,'&#960;'],['RESTORE',-1,'',2.1]],
 [['RUN',63,'STOP',1.6],['LOCK',-2,'SHIFT',1.6],['A',10],['S',13],['D',18],['F',21],['G',26],['H',29],['J',34],['K',37],['L',42],[':',45,'['],[';',50,']'],['=',53],['RETURN',1,'',2]],
 [['C=',61,'',1.2],['SHIFT',15,'',1.8],['Z',12],['X',23],['C',20],['V',31],['B',28],['N',39],['M',36],[',',47,'&lt;'],['.',44,'&gt;'],['/',55,'?'],['SHIFT',52,'',1.8],['&#8593;&#8595;',7,'CRSR',1.2],['&#8592;&#8594;',2,'CRSR',1.2]],
 [['',60,'',9,'sp']]
];
const KBF=[['F1',4,'F2'],['F3',5,'F4'],['F5',6,'F6'],['F7',3,'F8']];
const KMOD=new Set([15,52,58,61]);	// SHIFT, CTRL, C= : dotknij = zatrzask do nastepnego klawisza
function kbHex(){
  const all=new Set([...kbDown,...kbLatch]);if(kbLock)all.add(15);
  let hi=0,lo=0;all.forEach(k=>{if(k<32)lo|=1<<k;else hi|=1<<(k-32);});
  return (hi>>>0).toString(16).padStart(8,'0')+(lo>>>0).toString(16).padStart(8,'0');
}
function kbPaint(){document.querySelectorAll('#vKbd button[data-k]').forEach(b=>{const k=+b.dataset.k;
  b.classList.toggle('on',kbDown.has(k));b.classList.toggle('lat',kbLatch.has(k)||(k===-2&&kbLock)||(k===15&&kbLock));});}
function kbKey(k,down){
  if(k===-1){if(down){buzz();if(ws&&ws.readyState===1)ws.send('R');}return;}
  if(k===-2){if(down){buzz();kbLock=!kbLock;}}
  else if(KMOD.has(k)){if(down){buzz();kbLatch.has(k)?kbLatch.delete(k):kbLatch.add(k);}}
  else if(down){buzz();kbDown.add(k);}
  else{kbDown.delete(k);if(!kbDown.size)kbLatch.clear();}
  kbPaint();send();
}
function kbButton(d,cls){
  const b=document.createElement('button');
  b.dataset.k=d[1];b.innerHTML='<small>'+(d[2]||'')+'</small>'+d[0];
  b.style.width='calc(var(--u) * '+(d[3]||1)+')';
  if(cls)b.className=cls;
  b.addEventListener('pointerdown',e=>{b.setPointerCapture(e.pointerId);kbKey(+b.dataset.k,true);e.preventDefault();});
  b.addEventListener('pointerup',()=>kbKey(+b.dataset.k,false));
  b.addEventListener('pointercancel',()=>kbKey(+b.dataset.k,false));
  return b;
}
KB.forEach(row=>{const r=document.createElement('div');r.className='kr'+(row[0][4]==='sp'?' sp':'');
  row.forEach(d=>r.appendChild(kbButton(d)));$('kbMain').appendChild(r);});
KBF.forEach(d=>$('kbF').appendChild(kbButton([d[0],d[1],d[2],1.5],'f')));

// ---- pole tekstowe: tekst wpisywany w C64 klawisz po klawiszu ----
// Znaki bez klawisza na C64 sa pomijane; litery ze znakami (a z ogonkiem, u z kreska...) traca je
function kbAscii(s){
  const map={'\u0142':'l','\u0141':'L','\u00df':'ss','\u00e6':'ae','\u00c6':'AE','\u0153':'oe','\u0152':'OE','\u201e':'"','\u201c':'"','\u201d':'"','\u00ab':'"','\u00bb':'"',
    '\u2018':"'",'\u2019':"'",'\u2013':'-','\u2014':'-','\u2026':'...','\u00a0':' ','\t':' ','\u00a3':'\\','\u2191':'^','\u2190':'_','\u03c0':'~'};	// \ ^ _ ~ = funt, strzalki, pi
  let out='',bad='';
  for(const c of s.replace(/\r\n?/g,'\n').normalize('NFC')){
    const m=map[c]||c.normalize('NFD').replace(/[\u0300-\u036f]/g,'');
    if(map[c]||/^[\n -[\]^_a-z]+$/.test(m))out+=m;else if(!bad.includes(c))bad+=c;
  }
  return [out,bad];
}
const kbText=$('kbText'),kbRet=$('kbRet');
kbText.placeholder=tt('kbText');
try{kbRet.checked=localStorage.kbRet==='1';}catch(e){}
kbRet.onchange=()=>{try{localStorage.kbRet=kbRet.checked?'1':'0';}catch(e){}};
$('kbForm').onsubmit=e=>{
  e.preventDefault();
  if(!ws||ws.readyState!==1){shotShow(tt('wConnErr'));return;}
  let [s,bad]=kbAscii(kbText.value);
  if(kbRet.checked&&!s.endsWith('\n'))s+='\n';
  for(let i=0;i<s.length;i+=200)ws.send('t '+s.slice(i,i+200));
  kbText.value='';buzz();
  if(bad)shotShow(tt('kbSkip')+bad);
};
// Enter = wyslij, Shift+Enter = nowa linia (RETURN w srodku tekstu)
kbText.onkeydown=e=>{if(e.key==='Enter'&&!e.shiftKey&&!e.isComposing){e.preventDefault();$('kbForm').requestSubmit();}};

function vkToggle(){buzz();if(ws&&ws.readyState===1)ws.send('V');}
$('kbVk').onclick=vkToggle;$('jVk').onclick=vkToggle;$('pVk').onclick=vkToggle;

// ---- klawiatura komputera ----
// Joy: strzalki + spacja / ctrl. Pad: strzalki, Ctrl/spacja = A, X = B, Tab = SELECT, Enter = START, Esc = MENU, M = MUTE
const keys={ArrowUp:UP,ArrowDown:DOWN,ArrowLeft:LEFT,ArrowRight:RIGHT,' ':FIRE,Control:FIRE};
const padMap={ArrowUp:1,ArrowDown:2,ArrowLeft:4,ArrowRight:8,' ':16,Control:16,x:32,X:32,Tab:64,Enter:128,Escape:256,m:512,M:512};
function key(e,down){
  if(view==='joy'&&keys[e.key]){keyBits=down?keyBits|keys[e.key]:keyBits&~keys[e.key];send();e.preventDefault();}
  else if(view==='pad'&&padMap[e.key]){padKeys=down?padKeys|padMap[e.key]:padKeys&~padMap[e.key];send();e.preventDefault();}
}
addEventListener('keydown',e=>key(e,true));
addEventListener('keyup',e=>key(e,false));

// ---- przyciski urzadzenia (data-b = numer bitu IN_*) ----
document.querySelectorAll('button[data-b]').forEach(b=>{
  const bit=1<<parseInt(b.dataset.b);
  const set=on=>{if(on&&!(mask&bit))buzz();mask=on?(mask|bit):(mask&~bit);b.classList.toggle('on',on);send();};
  b.addEventListener('pointerdown',e=>{b.setPointerCapture(e.pointerId);set(true);e.preventDefault();});
  b.addEventListener('pointerup',()=>set(false));
  b.addEventListener('pointercancel',()=>set(false));
});

// ---- konfiguracja WiFi ----
let wCfg=null;
const wMsg=$('wMsg');
function wSay(m,cls){wMsg.textContent=m;wMsg.className=cls||'';}
function wMode(){return document.querySelector('input[name=mode]:checked').value;}
function wFill(){
  if(!wCfg)return;
  const sta=wMode()==='sta';
  $('wSsid').value=sta?wCfg.ssid:wCfg.ap_ssid;
  $('wPass').value=sta?wCfg.pass:wCfg.ap_pass;
}
async function wifiLoad(){
  wSay(tt('wLoading'));
  try{
    const r=await fetch('/api/wifi',{cache:'no-store'});
    wCfg=await r.json();
    document.querySelector('input[name=mode][value='+wCfg.mode+']').checked=true;
    wFill();
    $('wNow').textContent=wCfg.now?(tt('wNow')+wCfg.now):'';
    wSay('');
  }catch(e){wSay(tt('wLoadErr'),'err');}
}
document.querySelectorAll('input[name=mode]').forEach(r=>r.onchange=wFill);
$('wShow').onchange=e=>{$('wPass').type=e.target.checked?'text':'password';};
$('wForm').onsubmit=async e=>{
  e.preventDefault();
  const ssid=$('wSsid').value,pass=$('wPass').value;
  if(ssid.length<1||ssid.length>32){wSay(tt('wSsidLen'),'err');return;}
  if(pass.length>0&&pass.length<8){wSay(tt('wPassLen'),'err');return;}
  wSay(tt('wSaving'));
  try{
    const body=new URLSearchParams({mode:wMode(),ssid:ssid,pass:pass});
    const r=await fetch('/api/wifi',{method:'POST',body:body});
    const m=await r.text();
    if(r.ok){
      if(wCfg){if(wMode()==='sta'){wCfg.ssid=ssid;wCfg.pass=pass;}else{wCfg.ssid='';wCfg.ap_ssid=ssid;wCfg.ap_pass=pass;}}
      wSay(tt('wSaved'),'ok');
    }else wSay(m,'err');
  }catch(e){wSay(tt('wConnErr'),'err');}
};
$('wRestart').onclick=async()=>{
  if(!confirm(tt('wRestartAsk')))return;
  try{await fetch('/api/restart',{method:'POST'});}catch(e){}
  wSay(tt('wRestarting'),'ok');
};

// ---- pliki gier ----
let gDir='',gBusy=false;
function gEsc(s){return s.replace(/[&<>"]/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;'}[c]));}
function gSize(n){return n<1024?n+' B':n<1048576?(n/1024).toFixed(1)+' KB':n<1073741824?(n/1048576).toFixed(2)+' MB':(n/1073741824).toFixed(2)+' GB';}
function gMsg(s,err){const m=$('gMsg');m.textContent=s||'';m.style.color=err?'#f88':'#7f7';}
function gJoin(n){return gDir?gDir+'/'+n:n;}
async function gLoad(){
  $('gPath').textContent='/games/'+gDir;
  $('gUp').disabled=!gDir;
  const ul=$('gList');
  ul.innerHTML='<li class="empty">'+t('gLoading')+'</li>';
  try{
    const r=await fetch('/api/files?dir='+encodeURIComponent(gDir),{cache:'no-store'});
    if(!r.ok)throw new Error(await r.text());
    const j=await r.json();
    $('gFree').textContent=tt('gFree')+gSize(j.total-j.used)+tt('gOf')+gSize(j.total)+' ('+(j.src||'flash')+') · WiFi: '+j.wifi;
    const e=j.entries.sort((a,b)=>(b.d-a.d)||a.n.localeCompare(b.n,undefined,{sensitivity:'base'}));
    if(!e.length){ul.innerHTML='<li class="empty">'+t('gEmpty')+'</li>';return;}
    ul.innerHTML=e.map((x,i)=>'<li class="'+(x.d?'d':'f')+'" data-i="'+i+'"><span class="n">'+(x.d?'&#128193; ':'')+gEsc(x.n)+
      '</span><span class="s">'+(x.d?t('gFolder'):gSize(x.s))+'</span>'+(x.d?'':'<button class="run">&#9654;</button>')+
      '<button class="del">'+t('gDel')+'</button></li>').join('');
    ul.querySelectorAll('li').forEach(li=>{
      const x=e[li.dataset.i];
      if(x.d)li.querySelector('.n').onclick=()=>{gDir=gJoin(x.n);gMsg('');gLoad();};
      else li.querySelector('.run').onclick=()=>gRun(x);
      li.querySelector('.del').onclick=()=>gDel(x);
    });
  }catch(err){ul.innerHTML='';gMsg(tt('gListErr')+err.message,true);}
}
async function gRun(x){
  try{
    const r=await fetch('/api/run?path='+encodeURIComponent(gJoin(x.n)),{method:'POST'});
    gMsg(r.ok?tt('gRunning')+x.n:await r.text(),!r.ok);
  }catch(err){gMsg(tt('gErr')+err.message,true);}
}
async function gDel(x){
  if(gBusy)return;
  if(!confirm(tt('gDelAsk')+tt(x.d?'gDelDir':'gDelFile')+' "'+x.n+'"?'))return;
  try{
    const r=await fetch('/api/delete?path='+encodeURIComponent(gJoin(x.n)),{method:'POST'});
    const m=await r.text();
    gMsg(r.ok?tt('gDeleted')+x.n:m,!r.ok);
  }catch(err){gMsg(tt('gErr')+err.message,true);}
  gLoad();
}
function gPut(f){
  return new Promise((ok,bad)=>{
    const x=new XMLHttpRequest();
    x.open('POST','/api/upload?path='+encodeURIComponent(gJoin(f.name)));
    x.upload.onprogress=e=>{if(e.lengthComputable)$('gProg').value=e.loaded*100/e.total;};
    x.onload=()=>x.status===200?ok():bad(new Error(x.responseText||('HTTP '+x.status)));
    x.onerror=()=>bad(new Error(tt('gBroken')));
    x.send(f);
  });
}
$('gUp').onclick=()=>{gDir=gDir.split('/').slice(0,-1).join('/');gMsg('');gLoad();};
$('gRef').onclick=()=>{gMsg('');gLoad();};
$('gAdd').onclick=()=>{if(!gBusy)$('gFile').click();};
$('gFile').onchange=async()=>{
  const files=[...$('gFile').files];
  $('gFile').value='';
  if(!files.length)return;
  gBusy=true;$('gAdd').disabled=true;$('gProg').style.display='block';
  let done=0;
  try{
    for(const f of files){
      gMsg(tt('gUploading')+(done+1)+'/'+files.length+': '+f.name);
      $('gProg').value=0;
      await gPut(f);
      done++;
    }
    gMsg(tt('gUploaded')+done);
  }catch(err){gMsg(tt('gUpErr')+' ('+files[done].name+'): '+err.message,true);}
  gBusy=false;$('gAdd').disabled=false;$('gProg').style.display='none';
  gLoad();
};

// ---- puszczenie wszystkiego (zmiana widoku, wyjscie z karty) ----
function releaseAll(){
  keyBits=0;padKeys=0;spaceBit=0;kbDown.clear();kbLatch.clear();kbLock=false;kbPaint();jSpace.classList.remove('on');setNav(false);dirsOff.forEach(f=>f());setFire(false);
  mask=0;document.querySelectorAll('button[data-b].on').forEach(b=>b.classList.remove('on'));send();
}
document.addEventListener('contextmenu',e=>{if(e.target!==kbText&&view!=='wifi'&&view!=='games'&&view!=='set')e.preventDefault();});
addEventListener('blur',releaseAll);
document.addEventListener('visibilitychange',()=>{if(document.hidden)releaseAll();});

show(location.pathname.replace('/',''),false);
connect();
</script>
</body></html>
)HTML";

#endif // WEBPAGE_ESP32_H
