-- Test BizHawk de MDT4. MODE = niveau (du debut au mini-boss) | mid | boss | reel (sans invincibilite) | bombe | mort ; CHAR = suffixe libre ; RANG = 0..3 ; PUIS = puissance ; PHASE = phase de depart du boss
local D=os.getenv("TESTDIR"); local M=os.getenv("MODE"); local TAG=M..(os.getenv("CHAR") or "0")
dofile(D.."addr.lua"); local log=io.open(D..TAG..".txt","w")
local function r(a) return mainmemory.read_u16_be(a) end
local function w(a,v) mainmemory.write_u16_be(a,v) end
local mx,sum,cnt,mt,ms,l0
local function reset() mx,sum,cnt,mt,ms=0,0,0,0,0; l0=r(A.dbg+10) end
local function step(n,b) for i=1,n do joypad.set(b or {},1); emu.frameadvance(); if mx then local c=r(A.dbg); mx=math.max(mx,c); sum=sum+c; cnt=cnt+1; mt=math.max(mt,r(A.dbg+2)); ms=math.max(ms,r(A.dbg+4)) end end end
local function rep(tag) log:write(string.format("%-12s cpu moy %5.1f max %3d | balles %3d | sprites %2d | perdues %3d/%d | t=%d etat=%x pv=%d puis=%d pts=%d vies=%d perf=%d score=%d frolees=%d\n",tag,sum/cnt,mx,mt,ms,(r(A.dbg+10)-l0)%65536,cnt,r(A.stageT),r(A.dbg+14),r(A.dbg+12),r(A.power),r(A.points),r(A.lives),r(A.playperf),r(A.score)*65536+r(A.score+2),A.graze and r(A.graze) or -1)); log:flush(); reset() end
local function shot(n) client.screenshot(D..TAG.."_"..n..".png") end
local SKIP=tonumber(os.getenv("SKIP") or "1")      -- 1 : acces direct au jeu, sans logo ni ecrans de fin ; 2 : avec les ecrans de fin ; 0 : comme sur console
local function etat(v,b) for i=1,2400 do w(A.menuSkip,SKIP); if r(A.dbg+14)==v then step(6); return end; step(1,i%8<3 and b or {}) end; error(string.format("etat %x jamais atteint, vu %x",v,r(A.dbg+14))) end
local function vu(m,n,b) for i=1,n or 3000 do if r(A.dbg+14)==m then return true end; step(1,b and i%12<3 and b or {}) end; error(string.format("etat %x jamais atteint, vu %x",m,r(A.dbg+14))) end
local function tap(k,n) step(3,{[k]=true}); step(n or 12) end
local ok,err=pcall(function()
  if M:sub(1,4)=="menu" then dofile(D.."../menus.lua")({r=r,w=w,step=step,shot=shot,vu=vu,tap=tap,log=log,M=M:sub(6)}); return end
  client.unpause(); client.speedmode(6400); etat(0xA100); step(30); shot("depart")
  local trace; if os.getenv("TRACE") then local tf=io.open(D..TAG..".csv","w")      -- toutes les boulettes, a chaque image, pour test/vitesses.py : motif, image, bo.f, images perdues, liste (B droite, Y mouvement), x, y, vx, vy, image de boulette
    local function s16(a) return mainmemory.read_s16_be(a) end
    trace=function(k,n) local h=string.format("%d,%d,%d,%d,",k,n,r(A.bo+10),r(A.dbg+10)); local function l(t,a,c) for i=0,c-1 do local q=a+i*10; tf:write(h,t,",",r(q),",",r(q+2),",",s16(q+4),",",s16(q+6),",",r(q+8),"\n") end end; l("B",A.bullets,r(A.ctx+4)); l("Y",A.young,r(A.ny)) end end
  local PJ=tonumber(os.getenv("PERSO") or "0"); w(A.chr,PJ//2); w(A.shotType,PJ%2)      -- PERSO = 0 a 3 : Reimu A, Reimu B, Marisa A, Marisa B
  w(A.startStage,tonumber(os.getenv("STADE") or "1")-1)      -- STADE = 1 a 7
  if os.getenv("RANG") and os.getenv("RANG")~="" then w(A.optRank,tonumber(os.getenv("RANG"))) end
  if os.getenv("LG") then mainmemory.write_u8(A.lang,tonumber(os.getenv("LG"))) end; step(3,{Start=true}); for i=1,600 do if r(A.dbg+14)<0xA000 then break end; step(1) end; step(20); reset(); local f=0; local N=tonumber(os.getenv("STADE") or "1")-1; for i=1,400 do if r(A.stageN)==N then break end; step(1) end; step(4); if r(A.stageN)~=N then error("niveau "..r(A.stageN).." au lieu de "..N) end
  local P=tonumber(os.getenv("PUIS") or ""); if P then w(A.power,P) end
  local function play(n,vrai,extra) for i=1,n do f=f+1; if not vrai then w(A.inv,21) end
    local b={B=true,Left=(f%200<45),Right=(f%200>=100 and f%200<145)}; if extra then for k,v in pairs(extra) do b[k]=v end end; step(1,b) end end
  if M=="niveau" or M=="reel" then
    for i=1,8 do step(20); shot("t"..i) end
    for i=1,20 do play(140,M=="reel"); shot(string.format("n%02d",i)); rep("n"..i); if r(A.dbg+14)>=0xA000 then break end end
  elseif M=="mort" then play(200); w(A.lives,0); for i=1,6000 do if r(A.dbg+14)>=0xC000 then break end; w(A.inv,0); step(1,{Up=true}) end; step(20); shot("menu"); step(60); step(3,{B=true}); step(20); shot("reprise"); play(100); rep("apres")
  elseif M=="tirs" then play(60); for i,p in ipairs({1,6,12,16,24,32,48,72,96,128}) do w(A.power,p); play(60,false,{Left=false,Right=false}); shot("p"..string.format("%02d",i)); rep("puis"..p) end
  elseif M=="bombe" then play(400); w(A.bombs,3); reset(); play(3,false,{C=true}); for i=1,24 do play(10); shot(string.format("b%02d",i)) end; rep("bombe"); play(60); shot("fin")
  elseif M=="orange" then      -- PHASE = 0 a 5 : va a cette phase (points de vie abaisses) puis captures toutes les 12 images ; LENT : sans tirer
    local ph=tonumber(os.getenv("PHASE") or "0"); w(A.testJump,2); step(20)
    for i=1,400 do step(6,{B=true}); step(2); local p=r(A.dbg+14); if p>=0x200 and p<0xA00 and p%256>=1 then break end end
    for i=1,N>=4 and 5000 or 2000 do local p=r(A.dbg+14)%256; if p>=ph then break end; if p>=2 and (N<4 or r(A.bo+8)>0) and not (N==5 and p==13) then w(A.bo+4,N>=2 and r(A.bo+8)>0 and r(A.bo+8) or 1) end; play(1) end; reset()
    for i=1,30 do if ph<(({[0]=5,6,7,[3]=12,[4]=17,[5]=16})[N] or 9) and ph>=2 then w(A.bo+4,N==3 and r(A.dbg+14)//256==5 and 5900 or r(A.startStage)>0 and r(A.bo+8)+400 or ph==2 and 3000 or ph==3 and (i>15 and 600 or 1900) or 440) end; play(tonumber(os.getenv("PAS") or "12"),os.getenv("VRAI")~=nil,{B=false,Left=false,Right=false}); shot(string.format("x%02d",i)); if i%10==0 then rep("x"..i) end end
  elseif M=="motif" then      -- PHASE, puis MOTIFS = "0.5" : ces motifs l'un apres l'autre, DUREES images chacun ("100.260"), une capture toutes les PAS images du dernier ; SEEN : compteur de series ; SOEUR = 9 ou 10 pour l'Extra
    local ph=tonumber(os.getenv("PHASE") or "2"); w(A.testJump,2); step(20)
    for i=1,400 do step(6,{B=true}); step(2); local p=r(A.dbg+14); if p>=0x200 and p<0xB00 and p%256>=1 then break end end
    local so=tonumber(os.getenv("SOEUR") or "0"); for i=1,9000 do local v=r(A.dbg+14); local k,p=v//256,v%256; if (so==0 or k==so) and p>=ph and p<(k==8 and 20 or 12) and r(A.over)==0 then break end; if p>=2 and p~=13 and (p<9 or k<9) and (k~=9 or p~=5) and r(A.bo+8)<0x8000 then w(A.bo+4,r(A.bo+8)) end; play(1,false,{B=so==10 and i%6<3}) end; reset()
    local ms,ds={},{}; for m in (os.getenv("MOTIFS") or "0"):gmatch("%d+") do ms[#ms+1]=tonumber(m) end; for d in (os.getenv("DUREES") or "200"):gmatch("%d+") do ds[#ds+1]=tonumber(d) end
    for k,m in ipairs(ms) do if os.getenv("SEEN") then mainmemory.write_u8(A.bo+15,tonumber(os.getenv("SEEN"))) end; mainmemory.write_u8(A.bo+13,m); w(A.bo+10,0); local pas=tonumber(os.getenv("PAS") or "12"); local n=0
      while n<(ds[k] or 200) do w(A.bo+4,r(A.bo+8)<0x8000 and r(A.bo+8)+900 or 900); play(1,false,{B=false,Left=false,Right=false}); n=n+1; if trace then trace(k,n) end; if k==#ms and n%pas==0 then shot(string.format("k%02d",n//pas)) end end; rep("motif"..m) end
  elseif M=="explo" then      -- abat le boss phase apres phase : captures 6, 14 et 24 images apres chaque changement, puis toute la defaite ; SOEUR=10 : jusqu'a Gengetsu
    w(A.testJump,2); step(20); local so=tonumber(os.getenv("SOEUR") or "0")
    for i=1,3000 do local v=r(A.dbg+14); local k=v//256; if k>=2 and k<=10 and k>=so and v%256>=1 and r(A.over)==0 then break end; if k==9 and so==10 and v%256>=2 and v%256<9 then w(A.bo+4,r(A.bo+8)) end; w(A.inv,21); step(4,{B=true}); step(2) end; reset()
    local v,k,n,mort=r(A.dbg+14),99,0,false
    for i=1,6000 do local e=r(A.dbg+14); if e~=v then v=e; k=0; n=n+1; mort=mainmemory.read_u8(A.bo+18)>0 end; k=k+1
      if mort then if k%4==0 then shot(string.format("m%03d",k)) end; if k>=140 then break end
      elseif k==6 or k==14 or k==24 then shot(string.format("c%02d_%02d",n,k)) end
      if not mort and k>30 and e%256>=2 and r(A.bo+8)<0x8000 then w(A.bo+4,r(A.bo+8)) end; play(1,false,{B=false,Left=false,Right=false}) end; rep("explo")
  elseif M=="midmort" then      -- abat le mini-boss et montre sa defaite ; puis la mort du joueur
    play(60); w(A.testJump,1); for i=1,2000 do play(1); if r(A.dbg+14)//256==1 and r(A.dbg+14)%256>=(N==0 and 3 or 2) and mainmemory.read_u8(A.bo+18)==0 then break end end; play(30); w(A.bo+4,1); for i=1,300 do play(1); if mainmemory.read_u8(A.bo+18)>0 then break end end; reset()
    for i=1,13 do play(10); shot(string.format("m%02d",i)) end; rep("mini"); w(A.inv,0); for i=1,900 do step(1,{Up=true}); if r(A.missT)>0 then break end end; for i=1,10 do step(4); shot(string.format("p%02d",i)) end
  elseif M=="dia" then      -- debut du dialogue du boss : trames, texte progressif, eclair
    play(20); w(A.testJump,2); step(4); local n=0; for i=1,110 do step(5); n=n+1; shot(string.format("d%03d",n)); if r(A.dlgFin)>0 then step(2,{B=true}) end end
  elseif M=="extra" then      -- SOEUR = 9 (Mugetsu) ou 10 (Gengetsu), PHASE : va a cette phase puis captures toutes les PAS images ; IMG : compteur de la phase au depart ; BOMBE=1 ; FIN=1 : l'abat aussitot, DUREE = nombre de captures
    local so=tonumber(os.getenv("SOEUR") or "9"); local ph=tonumber(os.getenv("PHASE") or "2"); w(A.testJump,2); step(20)
    for i=1,3000 do local v=r(A.dbg+14); local k,p=v//256,v%256; if k==so and p>=ph then break end; if (k==9 or k==10) and p>=2 and p<9 and (r(A.bo+8)>0 or p==(k==9 and 6 or 8)) then w(A.bo+4,r(A.bo+8)) end; w(A.inv,21); step(4,{B=true}); step(2) end; reset(); if os.getenv('IMG') then w(A.bo+10,tonumber(os.getenv('IMG'))) end; if os.getenv('BOMBE') then play(20); w(A.bombs,3); play(3,false,{C=true}) end
    for i=1,tonumber(os.getenv("DUREE") or "30") do if ph>=2 and not os.getenv("FIN") and r(A.dbg+14)%256<9 then w(A.bo+4,r(A.bo+8)+400) end; if os.getenv("FIN") and r(A.dbg+14)%256>=2 then w(A.bo+4,r(A.bo+8)) end
      play(tonumber(os.getenv("PAS") or "12"),false,os.getenv("FIN") and {B=(i%2==0)} or {B=false,Left=false,Right=false}); shot(string.format("e%02d",i)); if i%10==0 then rep("e"..i.." v"..string.format("%x",r(A.dbg+14))) end; if r(A.dbg+14)==0xA100 then break end end
  elseif M=="finir" then      -- niveaux 5 et 6 : dialogue, combat abrege, mort du boss, fin de niveau, puis niveau suivant ou menu ; BOMBE=1 : une bombe a chaque phase
    w(A.testJump,2); step(20); for i=1,90 do step(6,{B=true}); step(4); if i%6==1 then shot(string.format("d%02d",i)) end; local p=r(A.dbg+14); if p>=0x200 and p<0xA00 and p%256>=1 then break end end
    local v,k=-1,0; for i=1,9000 do local e=r(A.dbg+14); if e<0x200 or e>=0xA00 or r(A.over)>0 then break end; local p=e%256; if p~=v then v=p; k=0 end; k=k+1; local b=os.getenv("BOMBE") and k==20; if b then w(A.bombs,3) end
      if k>(os.getenv("BOMBE") and 260 or 40) and p>=2 and not (N==5 and p==13) then w(A.bo+4,r(A.bo+8)) end; play(1,false,b and {C=true,B=false} or {B=false}); if os.getenv("BOMBE") and k%60==10 and k<260 then shot(string.format("b%02d_%03d",p,k)) end end; rep("mort"); for i=1,12 do play(10,false,{B=false}); shot(string.format("y%02d",i)) end
    for i=1,70 do step(8,{B=true}); step(22); shot(string.format("z%02d",i)); if r(A.dbg+14)==0xA100 then break end; if r(A.stageN)~=N then play(200); shot("suivant"); break end end; rep("fin niveau "..r(A.stageN))
  elseif M=="texte" then      -- LG = langue (0 a 4) : titres, toutes les pages des dialogues du niveau, bonus ; Extra : aussi celles entre les deux soeurs
    local n=0; local function dial(max) local t,k=r(A.stageT),0      -- une capture par page tant que le temps du niveau est arrete
      for i=1,max do step(1); if r(A.over)==3 then return end; if r(A.stageT)~=t then t=r(A.stageT); k=0 else k=k+1 end; if r(A.dlgFin)>0 then step(2); n=n+1; shot(string.format("p%02d",n)); step(2,{B=true}); step(2); k=0 elseif r(A.stageT)==t and k>2 then step(1,{Up=true}) elseif k==0 and n>0 and i>40 then return end end end
    for i=1,3 do play(40) shot("a"..i) end; if os.getenv("TITRE") then return end
    w(A.testJump,2); step(4); dial(900); play(60,false,{B=false}); shot("boss")
    if N==6 then for i=1,2500 do local v=r(A.dbg+14); if v//256==10 then break end; local t=r(A.stageT); if v%256>=2 and v%256<9 then w(A.bo+4,r(A.bo+8)>0 and r(A.bo+8) or 1); if r(A.bo+8)==0 then w(A.bo+4,0) end end; play(1,false,{B=(i%6<3)}); if r(A.stageT)==t then dial(900) end end; dial(600); play(60,false,{B=false}); shot("boss2") end
    w(A.over,2); step(2); dial(900); step(40); shot("bonus")
  elseif M=="suite" then      -- saute au mini-boss, l'abat, puis suit le niveau jusqu'au boss
    play(60); w(A.testJump,1); play(120); w(A.bo+4,1); play(300); reset(); for i=1,34 do play(140); shot(string.format("s%02d",i)); rep("s"..i); if r(A.dbg+14)>=0x200 then break end end
  elseif M=="attend" then      -- joue jusqu'a l'image IMG du niveau, puis DUREE captures toutes les PAS images
    local t0=tonumber(os.getenv("IMG") or "1600"); while r(A.stageT)<t0 do play(1) end; reset(); for i=1,tonumber(os.getenv("DUREE") or "20") do play(tonumber(os.getenv("PAS") or "4")); shot(string.format("a%02d",i)) end; rep("attend")
  elseif M=="entree" then      -- entree du boss : captures toutes les PAS images des la fin du dialogue ; IMG : images passees d'abord ; SOEUR=10 : Gengetsu
    w(A.testJump,2); step(20); local so=tonumber(os.getenv("SOEUR") or "0"); for i=1,3000 do local v=r(A.dbg+14); local k,p=v//256,v%256; if k>=2 and k<=10 and k>=so and p==0 and r(A.bo+10)>1 and r(A.bo+10)<20 then break end; if k==9 and so==10 and p>=2 and p<9 then w(A.bo+4,r(A.bo+8)) end; w(A.inv,21); step(3,{B=true}); step(1) end; reset()
    play(tonumber(os.getenv("IMG") or "1"),false,{B=false,Left=false,Right=false}); for i=1,tonumber(os.getenv("DUREE") or "24") do play(tonumber(os.getenv("PAS") or "8"),false,{B=false,Left=false,Right=false}); shot(string.format("e%02d",i)) end; rep("entree")
  elseif M=="touche" then      -- silhouettes : une capture par image, IMG images apres le debut (BOSS=1 : apres l'entree du boss, phase 2), DUREE images
    if os.getenv("BOSS") then w(A.testJump,2); step(20); for i=1,600 do step(6,{B=true}); step(2); local v=r(A.dbg+14); if v>=0x200 and v<0xB00 and v%256>=2 then break end end else play(60) end
    play(tonumber(os.getenv("IMG") or "300")); for i=1,tonumber(os.getenv("DUREE") or "40") do play(1); shot(string.format("i%03d",i)) end; rep("touche")
  elseif M=="mid" then play(60); w(A.testJump,1); play(4); reset(); for i=1,30 do play(40); shot(string.format("m%02d",i)); if i%3==0 then rep("m"..i) end end
  else play(20); w(A.testJump,2); step(30); shot("dial0"); for i=1,80 do step(6,{B=true}); step(6); if i%4==0 and i<=24 then shot("dial"..i) end; if r(A.dbg+14)>=0x200 and r(A.stageT)>r(A.bossT0 or A.stageT) then break end end
    reset(); local prev=-1
    for i=1,150 do if os.getenv("VITE") and i%6==0 and r(A.bo+4)>r(A.bo+8)+8 and r(A.bo+4)<0x8000 then w(A.bo+4,r(A.bo+8)+8) end; if os.getenv("BOMBE") and i==30 then w(A.bombs,3); play(3,false,{C=true}); for k=1,16 do play(12); shot(string.format("q%02d",k)) end end; local nt=os.getenv("LENT") and {B=false} or nil; play(20,false,nt); local p=r(A.dbg+14)%256; if i%4==0 or p~=prev then shot(string.format("o%03d_p%d",i,p)); rep("o"..i.." p"..p) end; prev=p; if r(A.over)>0 then break end end
    for i=1,40 do step(8,{B=true}); step(12); if i%2==0 then shot(string.format("z%02d",i)) end; if r(A.dbg+14)==0xA100 then break end; if r(A.over)==3 then step(80); shot("bonus"); rep("bonus"); step(600); shot("apres"); break end end
  end
end)
if not ok then log:write("ERREUR "..tostring(err).."\n"); shot("erreur") end
log:close(); client.exit()
