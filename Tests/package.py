import sys, tempfile, unittest, plistlib
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'Scripts'))
from CollectIOS import metadata

class PackageChecks(unittest.TestCase):
    def test_reject_incomplete_or_wrong_apps(self):
        with tempfile.TemporaryDirectory() as tmp:
            root=Path(tmp)
            info={'CFBundleExecutable':'Northshore','CFBundleIdentifier':'com.agsohbet.battleroyale',
                  'CFBundleSupportedPlatforms':['iPhoneOS']}
            def write(): (root/'Info.plist').write_bytes(plistlib.dumps(info))
            write()
            with self.assertRaisesRegex(ValueError,'Missing application executable'): metadata(root)
            (root/'Northshore').touch()
            with self.assertRaisesRegex(ValueError,'Missing Unreal game data'): metadata(root)
            (root/'map.pak').write_bytes(b'test')
            self.assertEqual(metadata(root).name,'Northshore')
            info['CFBundleSupportedPlatforms']=['iPhoneSimulator']
            write()
            with self.assertRaisesRegex(ValueError,'Expected iPhoneOS'): metadata(root)
            info['CFBundleSupportedPlatforms']=['iPhoneOS']
            info['CFBundleIdentifier']='com.example.other'
            write()
            with self.assertRaisesRegex(ValueError,'Unexpected'): metadata(root)
            info['CFBundleIdentifier']='com.agsohbet.battleroyale'
            write()
            (root/'embedded.mobileprovision').touch()
            with self.assertRaisesRegex(ValueError,'provisioned'): metadata(root)
if __name__=='__main__': unittest.main()
