import re,os
r=os.path.dirname(os.path.dirname(os.path.abspath(__file__))); d={}
for l in open(os.environ.get('SYM') or r+'/out/symbol.txt'):
    p=l.split(); p=p[:2]+[p[2].split('.')[0]] if len(p)>2 else p
    if len(p)>=3 and p[2] in('dbg','gath','inv','power','stageT','testJump','bo','chr','shotType','dream','points','ctx','over','tr','paused','triche','missT','bossPhase','seCount','startStage','stageN','lives','bombs','contN','optStage','optRank','playperf','saveState','lang','score','graze','cleared','overflow','items','clearT','dropN','lockT','las','lasFz','optSlow','optMus','optSe','slowOn','res','circ','decN','decT','spk','demoNum','demoP','demoN','px','py','menuSkip','cleared','optLives','joy','randbase','bullets','young','ny','dlgFin'): d[p[2]]=int(p[0],16)&(0xFFFFFF if p[2]=='bullet_tab' else 0xFFFF)
open(r+'/test/addr.lua','w').write('A={'+','.join(f'{k}={v}' for k,v in d.items())+'}\n'); print(d)
