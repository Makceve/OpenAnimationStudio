import ctypes,sys
from pathlib import Path
from rig2d import ik2
p=Path(__file__).parent;name='native_ik.dll' if sys.platform=='win32' else 'libnative_ik.so'
try:
 lib=ctypes.CDLL(str(p/name));lib.ik2_native.argtypes=[ctypes.c_double]*6+[ctypes.c_int,ctypes.POINTER(ctypes.c_double)];lib.ik2_native.restype=ctypes.c_int
 lib.ik2_batch.argtypes=[ctypes.c_int,ctypes.POINTER(ctypes.c_double),ctypes.POINTER(ctypes.c_double)];lib.ik2_batch.restype=ctypes.c_int
except (OSError,AttributeError):lib=None
def solve(base,target,l1,l2,bend=1):
 if lib is None:return ik2(base,target,l1,l2,bend)
 out=(ctypes.c_double*5)()
 if lib.ik2_native(*base,*target,l1,l2,bend,out):raise ValueError('invalid IK')
 return {'base':list(base),'joint':list(out[:2]),'end':list(out[2:4]),'target':list(target),'miss':out[4],'lengths':[l1,l2]}
