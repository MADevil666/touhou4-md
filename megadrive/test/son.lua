-- enregistrement audio par la salle de musique : MODE = title | stage | stage1b | ... | name, noms de src/music.h (le son est ecrit par l'option --dump-type de BizHawk) ; MUET=1 : silence, pour mesurer le fond
local D=os.getenv("TESTDIR"); dofile(D.."addr.lua"); local M=os.getenv("MODE")
local N={"title","stage","stage1b","orange","stage2","kurumi","stage3","elly","stage4","reimu","marisa","stage5","yuuka5","stage6","yuuka6","stage7","mugetsu","gengetsu","end1","end2","staff","name"}
local function step(n,b) for i=1,n do joypad.set(b or {},1); emu.frameadvance() end end
local function etat(v,b) for i=1,2400 do if mainmemory.read_u16_be(A.dbg+14)==v then break end; step(1,i%8<3 and b or {}) end step(8) end
client.unpause(); client.speedmode(6400); etat(0xA100,{Start=true}); for i=1,2 do step(3,{Down=true}); step(4) end; step(3,{B=true}); etat(0xA300); step(30)
for i,n in ipairs(N) do if n==M then break end; step(3,{Down=true}); step(6) end
step(3,{B=true}); step(20); client.screenshot(D..M.."_salle.png"); local l=io.open(D..M.."_salle.txt","w"); l:write(mainmemory.read_u16_be(A.dbg+12)); l:close(); while true do step(1) end
