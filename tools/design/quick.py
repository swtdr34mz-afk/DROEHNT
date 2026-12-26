"""an EXR as it would look: quick.py IN.exr OUT.jpg"""
import sys,numpy as np,cv2,OpenEXR
c=OpenEXR.File(sys.argv[1]).channels(); z=c['RGBA' if 'RGBA' in c else 'RGB'].pixels[...,:3]; z=np.maximum(z,0)*1.06; cv2.imwrite(sys.argv[2],(np.clip((z*(2.51*z+.03))/(z*(2.43*z+.59)+.14),0,1)**(1/2.2)*255)[...,::-1].astype('u1'),[1,92])
