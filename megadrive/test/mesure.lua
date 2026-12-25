-- joue un niveau en entier (joueur immobile et invincible, puissance 128, tir tenu, hasard fixe) ; une ligne par pas : t etat images perdues cpu boulettes. Lance par mesure.sh
local D=os.getenv("TESTDIR"); dofile(D.."addr.lua"); local T=os.getenv("TAG"); local N=tonumber(os.getenv("STADE")); local r,w=mainmemory.read_u16_be,mainmemory.write_u16_be
local log=io.open(D..T..".txt","w"); local function step(n,b) for i=1,n do joypad.set(b or {},1); emu.frameadvance() end end
local ok,err=pcall(function()
client.unpause(); client.speedmode(6400); for i=1,2400 do w(A.menuSkip,1); if r(A.dbg+14)==0xA100 then break end; step(1,i%8<3 and {Start=true} or {}) end; step(30)
local P=tonumber(os.getenv("PERSO") or "0"); w(A.chr,P//2); w(A.shotType,P%2); w(A.startStage,N-1); w(A.optRank,tonumber(os.getenv("RANG") or "1")); step(3,{Start=true})
for i=1,900 do if r(A.dbg+14)<0xA000 and r(A.stageT)>=8 then break end; step(1) end
w(A.power,128); w(A.triche,1); mainmemory.write_u8(A.dropN,0); w(A.randbase,0x4321)
local last,n,fr=0,0,0; local pl=r(A.dbg+10)
for f=1,60000 do
  local t,e=r(A.stageT),r(A.dbg+14); if (e>=0xA000 and f>60) or r(A.over)>=2 or r(A.stageN)~=N-1 then break end
  if t==last then n=n+1 else n=0 end; fr=fr+1
  if t~=last then local l=r(A.dbg+10); log:write(string.format("%d %x %d %d %d %d\n",t,e,fr,(l-pl)%65536,r(A.dbg),r(A.dbg+2))); pl=l; fr=0; last=t end
  step(1,{B=(n<12 or n%12<6)})
end
log:write(string.format("FIN t=%d etat=%x score=%d\n",r(A.stageT),r(A.dbg+14),r(A.score)*65536+r(A.score+2)))
end); if not ok then log:write("ERREUR "..tostring(err).."\n") end; log:close(); client.exit()
