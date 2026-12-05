-- SPDX-License-Identifier: BSD-3-Clause
-- Original UK1.5 -> card category -> DanaRun -> TRAP #0 -> DANAboy (prueba de controles).
-- Derivado de DANA-emu tests/palm_uk15_danarun_boot.lua: mismo arranque,
-- otras entradas tras el lanzamiento y volcado del LCD en 2 bpp (22400 bytes).
-- Physical pen/key fields only; every CPU/memory access here is observation.
if _G.DANABOY_STARTED then return end
_G.DANABOY_STARTED=true
local dest=assert(os.getenv("DANA_LCD_DUMP_DIR"))
local m=manager.machine
local cpu=m.devices[":maincpu"]
local bus=cpu.spaces.program
local log=assert(io.open(dest.."/danarun.txt","w"))
local function say(s) log:write(s.."\n");log:flush() end
local pen=assert(m.ioport.ports[":PEN"]:field(1))
local px=assert(m.ioport.ports[":PENX"]:field(0xffff))
local py=assert(m.ioport.ports[":PENY"]:field(0xffff))
local home
for tag,port in pairs(m.ioport.ports)do
 for name,field in pairs(port.fields)do
  if name=="Home" and (tag==":KEYS" or tag:match("^:EXKEY")) then home=field end
 end
end
assert(home,"Home key not mapped")
local setup={{1900,1960,0x8000,0x8000},{2220,2280,0x8000,0x8000},{2560,2620,0x0600,0x0c00},
 {2900,2960,0xf900,0xf300},{3240,3300,0x8000,0x6600},{3780,3840,0x7a00,0xf200},
 {4210,4270,0x7a00,0xf200},{5010,5070,0x8b00,0xf200}}
local frame,lasthash,cycle=0,nil,0
local keys={}
for tag,port in pairs(m.ioport.ports)do
 for name,field in pairs(port.fields)do
  if tag==":KEYS" or tag:match("^:EXKEY") then keys[name]=field end
 end
end
-- Entradas tras tocar DanaRun (cuadros relativos). Teclas por nombre del puerto
-- de dana-diag; lapiz en coordenadas de host 0..0xffff sobre los 560x160.
local typed={}
local function hold(at,name,len)
 assert(keys[name],"Unmapped "..name)
 typed[at]=typed[at]or{};table.insert(typed[at],{name,1})
 typed[at+len]=typed[at+len]or{};table.insert(typed[at+len],{name,0})
end
local shots={[400]="1_inicio"}
hold(450,"Right",60);hold(450,"Left Alt",60);shots[500]="2_derecha_A"   -- cruz + A (MAME)
hold(560,"Up",40);hold(560,"Left ctrl",40);shots[590]="3_arriba_B"      -- cruz + B (MAME)
hold(640,"1",30);hold(640,"5",30);shots[660]="4_start_select"          -- Start/Select (MAME)
hold(700,"X",30);hold(700,"Z",30);hold(700,"Return",30);hold(700,"Right shift",30)
shots[720]="5_alternativa_XZ_Enter_Shift"
local pens={{780,820,0x2db7,0x7000,"6_lapiz_cruz_arriba"},{860,900,0xe1d4,0xaccd,"7_lapiz_A"},
 {940,980,0xc3b7,0xc666,"8_lapiz_B"},{1020,1060,0x8925,0x8000,"9_lapiz_campo"}}
for _,p in ipairs(pens)do shots[p[1]+20]=p[5] end
shots[1100]="10_final"
local homeat,tapat,launched=5600,nil,nil
local uart,vec="",nil
local function framebuffer()
 local base=bus:read_u16(0xfffffa00)*65536+bus:read_u16(0xfffffa02)
 if base==0 or base>=0x01000000 then return nil end
 local t,h={},2166136261
 for a=base,base+22398,2 do
  local w=bus:read_u16(a)
  h=((h ~ w)*16777619)&0xffffffff
  t[#t+1]=string.char((w>>8)&255,w&255)
 end
 return table.concat(t),h,base
end
local function capture(why)
 local buf,h,base=framebuffer()
 if not buf then say(string.format("F=%d NO_FB %s",frame,why));return nil end
 local o=assert(io.open(string.format("%s/f_%05d_%s.bin",dest,frame,why),"wb"));o:write(buf);o:close()
 say(string.format("F=%d %s HASH=%08X LSSA=%08X LPICF=%02X LGPMR=%02X PC=%08X",frame,why,h,base,
  bus:read_u8(0xfffffa20),bus:read_u8(0xfffffa33),cpu.state.CURPC.value))
 return buf
end
-- Palm OS aun en 1 bpp: categoria con un solo icono (DanaRun).
local function single_icon(buf)
 local first,rest=0,0
 for y=18,95 do
  for x=0,69 do
   if buf:byte(y*70+x+1)~=0 then
    if x<8 then first=first+1 else rest=rest+1 end
   end
  end
 end
 say(string.format("F=%d ICONS first=%d rest=%d",frame,first,rest))
 return first>40 and rest==0
end
_G.DANABOY_T1=bus:install_write_tap(0xfffff906,0xfffff907,"uart1tx",function(a,d,k)
 if frame>5500 and (k&0xff)~=0 then
  local c=d&0xff
  uart=uart..((c>=32 and c<127) and string.char(c) or (c==10 and "\n" or ""))
  if c==10 or #uart>200 then say("UART "..uart:gsub("\n",""));uart="" end
 end
end)
local function press(x,y)
 px:set_value(x);py:set_value(y);pen:set_value(1);say(string.format("F=%d PEN %04X %04X",frame,x,y))
end
emu.register_frame_done(function()
 frame=frame+1
 for _,e in ipairs(setup)do
  if frame==e[1] then press(e[3],e[4]) end
  if frame==e[2] then pen:clear_value() end
 end
 if homeat and frame==homeat then home:set_value(1);cycle=cycle+1;say("F="..frame.." HOME "..cycle) end
 if homeat and frame==homeat+6 then home:clear_value() end
 if homeat and frame==homeat+250 then
  local buf=capture("categoria"..cycle)
  if buf and single_icon(buf) then homeat=nil;tapat=frame+20
  elseif cycle<12 then homeat=frame+50 else homeat=nil;say("NO_SINGLE_ICON_CATEGORY") end
 end
 if tapat and frame==tapat then press(0x0be0,0x3300) end
 if tapat and frame==tapat+30 then pen:clear_value();launched=frame;tapat=nil;say("F="..frame.." DANARUN_TAPPED") end
 if launched then
  local f=frame-launched
  for _,e in ipairs(typed[f] or {})do
   if e[2]==1 then keys[e[1]]:set_value(1) else keys[e[1]]:clear_value() end
   say(string.format("F=%d KEY %s %d",frame,e[1],e[2]))
  end
  for _,p in ipairs(pens)do
   if f==p[1] then press(p[3],p[4]) end
   if f==p[2] then pen:clear_value() end
  end
  if shots[f] then capture(shots[f]) end
  if f%500==0 then say(string.format("F=%d ALIVE PC=%08X SR=%04X",frame,cpu.state.CURPC.value,cpu.state.SR.value)) end
 end
 if (launched and frame>=launched+1150) or (not launched and not tapat and not homeat and frame>5600) then
  if #uart>0 then say("UART "..uart) end;say("END");m:exit()
 end
end)
