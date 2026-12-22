"""US-T993: draws Cpp/Content/Splash/Splash.bmp, the picture shown while the game starts, from the logo.

Run from the repo root: python tools/make_splash.py   (needs Pillow)
"""
import os
import random

from PIL import Image, ImageDraw, ImageFont, ImageOps

W, H = 960, 540
image = Image.new("RGB", (W, H), (3, 5, 10))
draw = ImageDraw.Draw(image)
random.seed(7)
for _ in range(420):
    v = random.randint(40, 190)
    draw.point((random.randrange(W), random.randrange(H)), (v, v, min(255, v + 20)))
logo = Image.open("Cpp/Content/Brand/logo.png").convert("L")
logo.thumbnail((190, 190))
# The logo is black lines on white: the lines become the ink.
image.paste(Image.new("RGB", logo.size, (240, 244, 250)), ((W - logo.width) // 2, 130), ImageOps.invert(logo))
font = ImageFont.truetype("C:/Windows/Fonts/arialbd.ttf", 52)
draw.text(((W - draw.textlength("SPACEGOD", font=font)) / 2, 345), "SPACEGOD", (240, 244, 250), font=font)
os.makedirs("Cpp/Content/Splash", exist_ok=True)
image.save("Cpp/Content/Splash/Splash.bmp")
