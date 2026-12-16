import numpy as np
import matplotlib.pyplot as plt
import math

fclk = 16e+6
ps = 1
top = 0xFF
fpwm = fclk/(ps*(1+top))
# print(fpwm)

fc = 5e+3
wc = fc*2*math.pi
R = 10e+3
C=1/(wc*R)
print(C)

# wpole = 62.5e+3;
#
w = np.linspace(0, 100e+3, 2000);
H = np.divide(wc, np.add(wc, w*1j))
#
# # plt.semilogx(s, np.multiply(20,np.log10(H)))
# plt.plot(w, H)
# plt.vlines([20e+3,fpwm], 0, 1)
#
# # f = 20e+3;
# # T = 1/f;
# # t = np.linspace(0,3*T,top)
# # x = np.cos(2*math.pi*f*t)
# # plt.plot(t,x)
# plt.show(block=True)
