# gennahled.py: obrazek nahledu odkazu (1280x640) ze stejne kresby jako banner -> repo/docs/social.png; nahrava se rucne v Settings -> Social preview
import re,subprocess,tempfile,os
s=open('repo/docs/banner.svg').read();T=5.2
s=re.sub(r'animation-delay:(-?[\d.]+)s',lambda m:'animation-delay:%.2fs'%(float(m[1])-T),s)
s=s.replace('</style>','.halo,.l1,.glow,.p1,.p2,.rec,.roll{animation-delay:-%gs!important}.rec{animation:none!important}*{animation-play-state:paused!important}</style>'%T)
a='M24 52V24H52M1228 24H1256V52M24 348V376H52M1228 376H1256V348';assert a in s
s=s.replace(a,'M256 40V16H280M1000 16H1024V40M256 360V384H280M1000 384H1024V360')
c=s.index('<circle class="rec"');p=s.rindex('<path',0,c);k=s.index('</g>',p);q=s[p:k];e=s.index('/>',c)+2
s=s[:p]+'<g transform="translate(-222 -14)">'+q+'</g></g><g transform="translate(-222 -14)">'+s[c:e]+'</g>'+s[e:]
s=s.replace('viewBox="0 0 1280 400"','viewBox="240 0 800 400" width="1280" height="640"').replace(' rx="14"','')
with tempfile.TemporaryDirectory() as d:
    open(d+'/n.html','w').write('<body style="margin:0;background:#000">'+s)
    subprocess.run(['timeout','40','chromium','--headless=new','--disable-gpu','--user-data-dir='+d+'/c','--hide-scrollbars','--window-size=1280,640','--virtual-time-budget=500','--screenshot='+os.path.abspath('repo/docs/social.png'),'file://'+d+'/n.html'],check=True,capture_output=True)
