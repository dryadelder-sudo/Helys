import tempfile
import unittest
import zipfile
from pathlib import Path
from apk_package import compare, payload, prepare

class ApkContract(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.base = Path(self.temp.name) / 'base.apk'
        self.out = Path(self.temp.name) / 'out.apk'

    def write(self, signed=False, changed=False):
        with zipfile.ZipFile(self.base, 'w') as z:
            z.writestr('AndroidManifest.xml', b'manifest')
            z.writestr('resources.arsc', b'resources')
            z.writestr('lib/arm64-v8a/libdevilutionx.so', b'changed' if changed else b'engine')
            if signed:
                z.writestr('META-INF/CERT.SF', b'signature')

    def test_strip_signatures_preserves_payload(self):
        self.write(signed=True)
        with self.assertRaises(ValueError):
            payload(self.base, require_unsigned=True)
        prepare(self.base, self.out)
        compare(self.base, self.out, require_unsigned=True)

    def test_changed_native_payload_is_rejected(self):
        self.write()
        prepare(self.base, self.out)
        self.write(changed=True)
        with self.assertRaises(ValueError):
            compare(self.base, self.out)

    def test_missing_native_library_is_rejected(self):
        with zipfile.ZipFile(self.base, 'w') as z:
            z.writestr('AndroidManifest.xml', b'manifest')
            z.writestr('resources.arsc', b'resources')
        with self.assertRaises(ValueError):
            payload(self.base)
