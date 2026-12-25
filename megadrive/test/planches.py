"""python test/planches.py sortie.png colonnes motif...   : assemble les captures de test/res"""
import sys,glob,os
from PIL import Image
R=os.path.join(os.path.dirname(os.path.abspath(__file__)),'res'); c=int(sys.argv[2]); F=[f for m in sys.argv[3:] for f in sorted(glob.glob(os.path.join(R,m+'.png')))]
I=[Image.open(f).convert('RGB') for f in F]; w,h=I[0].size; o=Image.new('RGB',(c*w,(len(I)+c-1)//c*h))
for i,m in enumerate(I): o.paste(m,(i%c*w,i//c*h))
o.save(sys.argv[1]); print(o.size,[os.path.basename(f)[:-4] for f in F])
