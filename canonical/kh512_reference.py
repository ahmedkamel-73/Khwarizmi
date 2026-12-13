# KH-512 v0.2 — التركيب المتفق عليه (انظر KH-512-REFERENCE.md)
S = "الكلمة هي الأصل، والترتيب هو الدليل، والعودة هي الإثبات"
SEP_CP = 0x2016; MOD = 0x110000
def rot1(x): return x[1:] + x[:1] if x else x
def rot2(x):
    if len(x) < 2: return x
    y = x[-2:] + x[:-2]; return [y[1], y[0]] + y[2:]
def rot3(x):
    y = x[::-1]; return y[1:] + y[:1] if y else y
ROTS = {1: rot1, 2: rot2, 3: rot3}
def mix(X):
    n = len(X); third = n // 3
    for _ in range(3):
        X = [(X[j]*31 + X[(j+1) % n] + X[(j+third) % n] + j) % MOD for j in range(n)]
    return X
def fingerprint(T_codes, N, P):
    m = ((N - 1) % 3) + 1
    Sm = ROTS[m]([ord(c) for c in S])
    W = Sm + [SEP_CP] + T_codes + [SEP_CP] + [ord(c) for c in str(N)] + [SEP_CP] + [ord(c) for c in P]
    X = mix(W); acc = [0]*128
    for j, x in enumerate(X): acc[j % 128] = (acc[j % 128]*31 + x + j) % 16
    for _ in range(3):
        acc = [(acc[j]*31 + acc[(j+1) % 128] + acc[(j+64) % 128] + j) % 16 for j in range(128)]
    return "".join(f"{d:x}" for d in acc), m
def chain(files_data):
    prev = "0"; out = {}
    for i, (name, data) in enumerate(files_data, 1):
        F, m = fingerprint([b for b in data], i, prev)
        out[name] = {"kh512": F, "rotation_method": m, "previous": prev}; prev = F
    return out
