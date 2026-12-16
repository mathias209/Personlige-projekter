import math

C1 = 50e-12
R3 = 10e+3
Fo = 50e+3 # cutoff
Q = 0.707 # should be under/equal 0.707
alpha = 1/Q
H = 1.01 # gain

k = 2*math.pi*Fo*C1;
m = alpha**2/4+(H-1)
C2 = m*C1
R1 = 2/(alpha*k)
R2 = alpha/(2*m*k)
R4 = R3/(H-1)

print(f"R1: {R1}\nR2: {R2}\nR3: {R3}\nR4: {R4}\nC1: {C1}\nC2: {C2}")
