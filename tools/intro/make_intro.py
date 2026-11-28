# gears-nx (2026-11-28, the user's request): the StevensND intro played before the Epic logo. The user's artwork
# (stevensnd.webp) is drawn in glowing red strokes (as LM-NX's intro), then shown in full colour with a flash, over red
# smoke and rising embers (the user's concept), and faded out; 4 s, no sound. tools/gears_intro_pack.py puts it in front
# of EpicLogo.bik.
#   py -3 tools/intro/make_intro.py tools/intro/stevensnd.webp OUT.mp4 [width height fps]
import subprocess, sys
import numpy as np
import cv2

src, out = sys.argv[1], sys.argv[2]
W = int(sys.argv[3]) if len(sys.argv) > 3 else 1920
H = int(sys.argv[4]) if len(sys.argv) > 4 else 1080
FPS = int(sys.argv[5]) if len(sys.argv) > 5 else 60
DUR = 4.0
N = int(DUR * FPS)
FF = r"C:\Users\Stevens\ffmpeg-vm\bin\ffmpeg.exe"
rng = np.random.default_rng(7)

img = cv2.imread(src, cv2.IMREAD_COLOR)
img = cv2.resize(img, (W, H), interpolation=cv2.INTER_LANCZOS4).astype(np.float32) / 255.0
s = W / 1920.0

# --- contornos para el trazo ---
gray = cv2.cvtColor((img * 255).astype(np.uint8), cv2.COLOR_BGR2GRAY)
gray = cv2.GaussianBlur(gray, (0, 0), 1.6 * s)
edges = cv2.Canny(gray, 40, 110)
cnts, _ = cv2.findContours(edges, cv2.RETR_LIST, cv2.CHAIN_APPROX_NONE)
cnts = [c[:, 0, :] for c in cnts if len(c) > 25 * s]
cx, cy = W * 0.5, H * 0.45
strokes = []
for c in cnts:
    d = np.hypot(c[:, 0] - cx, c[:, 1] - cy).min() / np.hypot(cx, cy)
    start = 0.25 + 0.75 * d + rng.uniform(0, 0.25)          # del centro hacia fuera
    length = 0.35 + rng.uniform(0, 0.35) + len(c) / (4000 * s)
    strokes.append((c.astype(np.int32), start, length))
print(f"{len(strokes)} trazos")

# --- humo: ruido de baja frecuencia que sube ---
def noise(h, w, cell):
    n = rng.random((h // cell + 3, w // cell + 3)).astype(np.float32)
    return cv2.resize(n, ((w // cell + 3) * cell, (h // cell + 3) * cell), interpolation=cv2.INTER_CUBIC)
smoke_layers = [noise(H * 2, W, int(c * s)) for c in (220, 110, 60)]
yy, xx = np.mgrid[0:H, 0:W].astype(np.float32)
vign = np.clip(1.15 - np.hypot((xx - W / 2) / (W * 0.62), (yy - H / 2) / (H * 0.62)), 0, 1) ** 1.4
bottom = np.clip((yy / H - 0.25) / 0.75, 0, 1) ** 1.2

def smoke(t):
    acc = np.zeros((H, W), np.float32)
    for i, (L, wgt) in enumerate(zip(smoke_layers, (0.55, 0.3, 0.15))):
        off = int((t * (60 + 45 * i) * s) % H)
        acc += wgt * L[H - off:2 * H - off, :W]
    acc = np.clip((acc - 0.42) * 2.2, 0, 1)
    return acc * (0.35 + 0.65 * bottom)

# --- ascuas ---
NE = int(260)
ex = rng.uniform(0, W, NE); ey = rng.uniform(H * 0.2, H * 1.2, NE)
evy = rng.uniform(70, 260, NE) * s; evx = rng.uniform(-30, 30, NE) * s
esz = rng.uniform(1.0, 3.2, NE) * s; eph = rng.uniform(0, 6.28, NE); efr = rng.uniform(4, 11, NE)

def embers(t):
    lay = np.zeros((H, W), np.float32)
    x = (ex + evx * t + 25 * s * np.sin(t * 1.7 + eph)) % W
    y = (ey - evy * t) % (H * 1.1) - H * 0.05
    a = 0.55 + 0.45 * np.sin(t * efr + eph)
    for i in range(NE):
        cv2.circle(lay, (int(x[i]), int(y[i])), max(1, int(esz[i])), float(a[i]), -1, cv2.LINE_AA)
    return lay

def ease(x):
    x = np.clip(x, 0, 1); return x * x * (3 - 2 * x)

RED = np.array([0.08, 0.10, 0.95], np.float32)       # BGR
EMB = np.array([0.15, 0.45, 1.00], np.float32)
WHITE = np.array([0.92, 0.92, 1.0], np.float32)

ff = subprocess.Popen([FF, "-v", "error", "-y", "-f", "rawvideo", "-pix_fmt", "bgr24", "-s", f"{W}x{H}",
                       "-r", str(FPS), "-i", "-", "-c:v", "libx264", "-preset", "slow", "-crf", "14",
                       "-pix_fmt", "yuv420p", "-movflags", "+faststart", out], stdin=subprocess.PIPE)

for f in range(N):
    t = f / FPS
    # trazos progresivos
    st = np.zeros((H, W), np.float32)
    for c, start, length in strokes:
        p = (t - start) / length
        if p <= 0: continue
        k = len(c) if p >= 1 else max(2, int(len(c) * ease(p)))
        cv2.polylines(st, [c[:k]], False, 1.0, max(1, int(1.6 * s)), cv2.LINE_AA)
    glow = cv2.GaussianBlur(st, (0, 0), 6 * s)
    fill = ease((t - 1.55) / 0.7)                      # relleno a todo color
    stroke_a = (1 - ease((t - 1.9) / 0.6))
    zoom = 1.06 - 0.06 * ease(t / 3.2)
    M = cv2.getRotationMatrix2D((W / 2, H / 2), 0, zoom)
    pic = cv2.warpAffine(img, M, (W, H), flags=cv2.INTER_LINEAR)
    stw = cv2.warpAffine(np.dstack([st, glow]), M, (W, H))
    st, glow = stw[..., 0], stw[..., 1]

    base = pic * fill
    # humo rojo
    sm = smoke(t) * vign * (0.55 * ease(t / 0.8)) * (1 - 0.5 * fill)
    frame = sm[..., None] * np.array([0.05, 0.06, 0.55], np.float32)
    # trazo: núcleo blanco con halo rojo
    frame += (st * stroke_a)[..., None] * WHITE * 0.9
    frame += (glow * stroke_a * 1.8)[..., None] * RED
    # destello al rellenar
    flash = np.exp(-((t - 1.75) / 0.12) ** 2) * 0.35
    frame += flash * vign[..., None] * RED
    # latido del rojo una vez relleno
    if fill > 0:
        redmask = np.clip(pic[..., 2] - pic[..., 1] * 1.4, 0, 1)
        frame += (redmask * fill * (0.12 + 0.10 * np.sin(t * 5)))[..., None] * RED
    # ascuas con halo
    e = embers(t) * ease(t / 0.5)
    eg = cv2.GaussianBlur(e, (0, 0), 3 * s)
    frame += (e * 0.9 + eg * 1.6)[..., None] * EMB
    # los efectos se suman sin quemar ni apagar la imagen
    frame = base + (1 - base) * (1 - np.exp(-frame * 1.25))
    frame *= ease(t / 0.25) * (1 - ease((t - 3.35) / 0.65))
    ff.stdin.write((np.clip(frame, 0, 1) * 255).astype(np.uint8).tobytes())
    if f % 30 == 0: print(f"{f}/{N}", flush=True)

ff.stdin.close(); ff.wait()
print("hecho", out)
