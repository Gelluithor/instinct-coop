# rozbal.py: skripty, mapy (edf) a jazyk z puvodni hry do rozbor/ (jen cteni hry)
import zipfile,glob,os
G='/mnt/nvme0n1p1/SteamLibrary/steamapps/common/Instinct/gameres/';O='/mnt/nvme0n1p1/instinct-coop/rozbor/'
for f in sorted(glob.glob(G+'**/*.pak',recursive=True)):
    try:z=zipfile.ZipFile(f)
    except Exception as e:print('ne',f,e);continue
    b=os.path.basename(f)[:-4];n=0
    for i in z.infolist():
        nm=i.filename.replace('\\','/').lower()
        if '..' in nm or nm.startswith('/'):continue
        if nm.endswith(('.lua','.cfg','.lang','.txt')):p=O+'pak/'+b+'/'+nm
        elif nm.endswith('.ds2edf'):p=O+'edf/'+os.path.basename(nm)[:-7]+'.edf'
        else:continue
        os.makedirs(os.path.dirname(p),exist_ok=True)
        d=z.read(i)
        try:d=d.decode('cp1251').replace('\r\n','\n').encode() 
        except Exception:pass
        open(p,'wb').write(d);n+=1
    if n:print(b,n)
