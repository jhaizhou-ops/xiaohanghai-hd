"""签名并装到真机。用法：install.py 设备UDID [应用.app]，默认装 app/bin/phone/海路.app。
只用本机这一张签名，配通配描述文件，不改账号、不建证书；包名是本游戏自己的，不碰手机上别的应用。"""
import hashlib,plistlib,shutil,subprocess as sp,sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
from stamp import ID
import os;CERT=os.environ.get('SIGN_CERT') or sys.exit('先设 SIGN_CERT＝自己那张签名证书的 SHA-1，security find-identity -p codesigning 看得到')
udid=sys.argv[1];app=Path(sys.argv[2] if len(sys.argv)>2 else Path(__file__).resolve().parents[1]/'bin/phone/海路.app')
info=plistlib.loads((app/'Info.plist').read_bytes());own=info['CFBundleIdentifier'];assert own==ID,own
def fits(f):
    p=plistlib.loads(sp.run(['security','cms','-D','-i',f],capture_output=True,check=True).stdout);i=p['Entitlements']['application-identifier'];team=p['TeamIdentifier'][0]
    ok=i in(f'{team}.*',f'{team}.{own}') and udid in p.get('ProvisionedDevices',[]) and CERT in[hashlib.sha1(c).hexdigest().upper() for c in p['DeveloperCertificates']];return p if ok else None
for f in sorted((Path.home()/'Library/Developer/Xcode/UserData/Provisioning Profiles').glob('*.mobileprovision'),key=lambda f:-f.stat().st_mtime):
    p=fits(f)
    if p:break
else:sys.exit('没有合用的描述文件')
shutil.copyfile(f,app/'embedded.mobileprovision');team=p['TeamIdentifier'][0];ent=app.parent/'entitlements.plist'
ent.write_bytes(plistlib.dumps({'application-identifier':f'{team}.{own}','com.apple.developer.team-identifier':team,'get-task-allow':True}))
sp.run(['codesign','--force','--sign',CERT,'--timestamp=none','--entitlements',ent,app],check=True);sp.run(['codesign','--verify','--strict',app],check=True)
print('签好了',p['Name'],p['ExpirationDate'].date());sp.run(['xcrun','devicectl','device','install','app','--device',udid,app],check=True)
