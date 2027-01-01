# prints the pictures, full size, into the log
import base64, glob, io, sys
from PIL import Image
for f in sorted(glob.glob('shots/*.png')):
    try: i = Image.open(f).convert('RGB')
    except Exception as e: print(f, e); continue
    b = io.BytesIO(); i.save(b, 'JPEG', quality=92, subsampling=0); s = base64.b64encode(b.getvalue()).decode(); n = f[6:-4]
    for k in range(0, len(s), 8000): print('SHOT', n, s[k:k + 8000])
