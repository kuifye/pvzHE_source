"""Large PCK entries remain readable over SMB and detect truncation."""
import io,unittest
from pvztool.formats.pck_tool import Pck,PACK_REL_FILEBASE
class LimitedFile(io.BytesIO):
 def read(self,n=-1):
  if n>4*1024*1024: raise OSError("remote read too large")
  return super().read(n)
class PckReads(unittest.TestCase):
 def test_chunked_relative_entry(self):
  payload=b"abcde"*(2*1024*1024)
  p=Pck.__new__(Pck);p.flags=PACK_REL_FILEBASE;p.file_base=3;p.f=LimitedFile(b"123xy"+payload)
  self.assertEqual(p.read({"offset":2,"size":len(payload),"path":"atlas"}),payload)
 def test_truncation_is_an_error(self):
  p=Pck.__new__(Pck);p.flags=0;p.file_base=0;p.f=LimitedFile(b"short")
  with self.assertRaises(EOFError):p.read({"offset":0,"size":100,"path":"missing"})
if __name__=="__main__":unittest.main()
