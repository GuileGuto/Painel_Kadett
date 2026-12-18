# Desenha os ícones de painel (estilo ISO 2575) e gera src/icons.c (LVGL 8, ALPHA_8BIT)
import cairocffi as cairo, math, sys
W, H = 22, 20

def canvas():
    s = cairo.ImageSurface(cairo.FORMAT_A8, W, H); c = cairo.Context(s)
    c.set_source_rgba(0, 0, 0, 1); c.set_line_cap(cairo.LINE_CAP_ROUND); c.set_line_join(cairo.LINE_JOIN_ROUND)
    return s, c

def wave(c, x0, x1, y, amp=1.1, per=5.0, lw=1.5):
    c.set_line_width(lw); c.move_to(x0, y)
    x = x0
    while x <= x1:
        c.line_to(x, y + amp * math.sin((x - x0) / per * 2 * math.pi)); x += 0.25
    c.stroke()

def temp():
    s, c = canvas()
    c.rectangle(9.6, 1.2, 2.8, 10.5); c.fill()            # haste
    c.arc(11, 12.6, 3.0, 0, 2 * math.pi); c.fill()        # bulbo
    c.set_line_width(1.4)
    for y in (3.2, 6.0, 8.8): c.move_to(13.8, y); c.line_to(16.6, y); c.stroke()  # marcas
    wave(c, 1.0, 6.2, 16.0); wave(c, 15.8, 21.0, 16.0)    # ondas (água)
    wave(c, 1.0, 21.0, 19.0, amp=1.0)
    return s

def oil():
    s, c = canvas()
    c.move_to(5, 9); c.line_to(14, 9); c.line_to(15.8, 15.5); c.line_to(3.4, 15.5); c.close_path(); c.fill()  # corpo
    c.rectangle(7.8, 6.8, 3.4, 2.4); c.fill()                                                                # tampa
    c.set_line_width(1.5); c.move_to(5, 10.5); c.line_to(1.2, 8.6); c.line_to(1.2, 12.6); c.line_to(3.6, 14.6); c.stroke()  # alça
    c.move_to(13.8, 10); c.line_to(20.8, 6.6); c.line_to(21.4, 7.8); c.line_to(15.2, 12.8); c.close_path(); c.fill()  # bico
    c.move_to(20.9, 10.2); c.line_to(22.0, 13.0); c.arc(20.9, 13.4, 1.25, -0.3, math.pi + 0.3); c.close_path(); c.fill()  # gota
    return s

def fuel():   # pressão de combustível: gota + seta para cima
    s, c = canvas()
    cx, cy, r = 9, 13, 5.3
    c.move_to(cx, 1.2); c.curve_to(cx+1.5, 4.5, cx+r, 8.5, cx+r, cy)
    c.arc(cx, cy, r, 0, math.pi); c.curve_to(cx-r, 8.5, cx-1.5, 4.5, cx, 1.2); c.fill()
    c.set_line_width(1.6)
    c.move_to(17.5, 17.5); c.line_to(17.5, 5.5); c.stroke()
    c.move_to(17.5, 3.0); c.line_to(20.6, 7.2); c.line_to(14.4, 7.2); c.close_path(); c.fill()
    return s

icons = {'icon_temp': temp(), 'icon_oil': oil(), 'icon_fuel': fuel()}

out = ['// Gerado por make_icons.py — ícones de painel (ALPHA_8BIT, cor via img_recolor)',
       '#include <lvgl.h>', '']
for name, s in icons.items():
    s.flush(); st = s.get_stride(); buf = bytes(s.get_data())
    px = [buf[y * st + x] for y in range(H) for x in range(W)]
    out.append(f'static const uint8_t {name}_map[] = {{')
    for y in range(H): out.append('  ' + ','.join(f'0x{v:02x}' for v in px[y*W:(y+1)*W]) + ',')
    out.append('};')
    out.append(f'const lv_img_dsc_t {name} = {{\n  .header = {{ .cf = LV_IMG_CF_ALPHA_8BIT, .always_zero = 0, .reserved = 0, .w = {W}, .h = {H} }},\n  .data_size = {W*H},\n  .data = {name}_map,\n}};\n')
open(sys.argv[1], 'w').write('\n'.join(out))

# prévia ampliada
from PIL import Image
prev = Image.new('L', (W * 3 * 8 + 40, H * 8 + 20), 30)
for i, s in enumerate(icons.values()):
    st = s.get_stride(); buf = bytes(s.get_data())
    im = Image.frombytes('L', (W, H), b''.join(buf[y*st:y*st+W] for y in range(H))).resize((W*8, H*8), Image.NEAREST)
    prev.paste(im, (10 + i * (W * 8 + 10), 10))
prev.save('icons_preview.png')
