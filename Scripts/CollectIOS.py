"""Collect only a fresh, device-targeted, unsigned, cooked Kül Hattı application."""
from pathlib import Path
import os, plistlib, shutil, subprocess, sys, zipfile

def metadata(app):
    with (app/'Info.plist').open('rb') as f:
        info=plistlib.load(f)
    exe=info.get('CFBundleExecutable','')
    if not exe or Path(exe).name!=exe or not (app/exe).is_file():
        raise ValueError('Missing application executable')
    if info.get('CFBundleIdentifier')!='com.agsohbet.kulhatti':
        raise ValueError('Unexpected bundle identifier')
    if 'iPhoneOS' not in info.get('CFBundleSupportedPlatforms',[]):
        raise ValueError('Expected iPhoneOS')
    for key in ('UISupportedInterfaceOrientations','UISupportedInterfaceOrientations~ipad'):
        values=info.get(key,info.get('UISupportedInterfaceOrientations',[]))
        if not values or not set(values)<=set(['UIInterfaceOrientationLandscapeRight','UIInterfaceOrientationLandscapeLeft']):
            raise ValueError('Expected landscape-only orientation')
    if not info.get('NSMotionUsageDescription') or not info.get('NSLocalNetworkUsageDescription'):
        raise ValueError('Missing motion or local network purpose string')
    if (app/'_CodeSignature').exists() or (app/'embedded.mobileprovision').exists():
        raise ValueError('Signed or provisioned bundle')
    if not any(p.is_file() and p.stat().st_size>0 and p.suffix.lower() in ('.pak','.ucas') for p in app.rglob('*')):
        raise ValueError('Missing Unreal game data')
    return app/exe

def validate(app,stamp):
    exe=metadata(app)
    if exe.stat().st_mtime<stamp:
        raise ValueError('Stale executable')
    if not os.access(exe,os.X_OK):
        raise ValueError('Executable flag missing')
    info=subprocess.check_output(['xcrun','vtool','-show-build',str(exe)],text=True)
    if 'platform IOS' not in info or 'SIMULATOR' in info:
        raise ValueError('Wrong Mach-O platform')
    subprocess.run(['xcrun','lipo',str(exe),'-verify_arch','arm64'],check=True)
    result=subprocess.run(['codesign','-d',str(app)],capture_output=True,text=True)
    if not result.returncode or 'not signed at all' not in result.stderr.lower():
        raise ValueError('Bundle is signed or its status is unknown')
    return exe.name

def collect(work,root):
    marker=(work/'start').stat().st_mtime
    for i,ipa in enumerate((work/'export').rglob('*.ipa')):
        subprocess.run(['ditto','-x','-k',str(ipa),str(work/('unpack%d'%i))],check=True)
    candidates=list(work.rglob('*.app'))
    for base in (root/'Binaries/IOS',root/'Saved/StagedBuilds/IOS'):
        candidates.extend(base.rglob('*.app'))
    for app in candidates:
        try:
            exe=validate(app,marker)
        except (OSError,ValueError,subprocess.CalledProcessError) as err:
            print('Rejected',app.name,str(err))
            continue
        payload=work/'package/Payload'
        payload.mkdir(parents=True)
        subprocess.run(['ditto',str(app),str(payload/app.name)],check=True)
        archive=work/'Kul-Hatti-7.1-Unsigned.ipa'
        subprocess.run(['ditto','-c','-k','--norsrc','--keepParent',str(payload),str(archive)],check=True)
        with zipfile.ZipFile(archive) as z:
            if z.testzip() is not None or not (z.getinfo('Payload/'+app.name+'/'+exe).external_attr>>16)&0o111:
                raise ValueError('Archive integrity or mode check failed')
        shutil.move(str(archive),root/'Artifacts'/archive.name)
        print('Validated iOS package',archive.name)
        return
    raise SystemExit('No new valid unsigned iOS app. Inspect UAT packaging and signing diagnostics.')

if __name__=='__main__':
    collect(Path(sys.argv[1]),Path(sys.argv[2]))
