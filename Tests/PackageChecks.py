"""Exercise the metadata gate with temporary fixtures. Does not emulate a device or compile an IPA."""
import plistlib,runpy,tempfile
from pathlib import Path
root=Path(__file__).resolve().parents[1]
metadata=runpy.run_path(str(root/'Scripts/CollectIOS.py'))['metadata']
ini=(root/'Config/DefaultEngine.ini').read_text()
def setting(k):
    return next(line.split('=',1)[1] for line in ini.splitlines() if line.startswith(k+'='))
assert setting('bSupportsPortraitOrientation')=='False'
assert setting('bSupportsUpsideDownOrientation')=='False'
assert setting('bSupportsLandscapeLeftOrientation')=='True'
assert setting('bSupportsLandscapeRightOrientation')=='True'
assert setting('Orientation')=='SensorLandscape'
def rejects(app):
    try: metadata(app)
    except ValueError:return
    raise AssertionError("Bad app metadata accepted")
with tempfile.TemporaryDirectory() as tmp:
    app=Path(tmp)/'Fixture.app';app.mkdir()
    exe=app/'Fixture';exe.write_bytes(b'test')
    plist=app/'Info.plist'
    document=plistlib.loads(('<plist version="1.0"><dict>'+setting('AdditionalPlistData')+'</dict></plist>').encode())
    document.update(CFBundleExecutable=exe.name,CFBundleIdentifier=setting('BundleIdentifier'),CFBundleSupportedPlatforms=['iPhoneOS'],UISupportedInterfaceOrientations=['UIInterfaceOrientationLandscapeLeft'])
    plist.write_bytes(plistlib.dumps(document))
    rejects(app)
    (app/'Fixture.pak').write_bytes(b'test')
    assert metadata(app)==exe
    for k,v in [('UISupportedInterfaceOrientations',['UIInterfaceOrientationPortrait']),('UISupportedInterfaceOrientations~ipad',[]),('NSMotionUsageDescription',''),('NSLocalNetworkUsageDescription',''),('CFBundleSupportedPlatforms',['iPhoneSimulator']),('CFBundleExecutable','unknown'),('CFBundleIdentifier','wrong')]:
        plist.write_bytes(plistlib.dumps({**document,k:v}));rejects(app)
print('OK: mobile configuration and iOS metadata fixtures')
