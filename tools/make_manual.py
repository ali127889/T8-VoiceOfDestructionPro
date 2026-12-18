#!/usr/bin/env python3
# Makes the manual PDFs (three in docs/, the private one in docs-private/) from docs/manual/manual.md (one source). Run after any change to the manual:  python tools/make_manual.py
# Needs: python "markdown" package and wkhtmltopdf (or Chrome). The PDFs are committed to docs/ and packaged by build-release.ps1.
import pathlib, re, subprocess, sys, html, markdown
root = pathlib.Path(__file__).resolve().parent.parent
src = (root / 'docs' / 'manual' / 'manual.md').read_text(encoding='utf-8')
tag = re.search(r'kBuildTag = "([^"]+)"', (root / 'dll' / 'ExtrasState.h').read_text(encoding='utf-8')).group(1)
CSS = """
body{font-family:'Segoe UI',Arial,Helvetica,sans-serif;font-size:13pt;line-height:1.45;color:#1b1f23;margin:0}
h1{font-size:20pt;color:#14532d;border-bottom:2px solid #14532d;padding-bottom:4px;margin-top:26px;page-break-before:auto;margin-top:34px}
h1:first-of-type{page-break-before:avoid;font-size:26pt;border:none}
h2{font-size:14pt;color:#14532d;margin-top:20px} p,li{margin:5px 0}
table{border-collapse:collapse;width:100%;margin:10px 0;page-break-inside:avoid} th,td{border:1px solid #9aa5a0;padding:5px 8px;vertical-align:top;text-align:left} th{background:#e3efe8}
code{background:#eef1ef;padding:0 3px} blockquote{background:#f1f6f3;border-left:4px solid #3b8f62;margin:10px 0;padding:6px 12px}
"""
def footer(pdf, text):   # page numbers on every page (wkhtmltopdf of this kind cannot do it)
    import io
    from pypdf import PdfReader, PdfWriter
    from reportlab.pdfgen import canvas
    rd = PdfReader(str(pdf)); wr = PdfWriter(); n = len(rd.pages)
    for i, pg in enumerate(rd.pages):
        w, h = float(pg.mediabox.width), float(pg.mediabox.height)
        buf = io.BytesIO(); c = canvas.Canvas(buf, pagesize=(w, h)); c.setFont('Helvetica', 8); c.setFillGray(0.4)
        c.drawCentredString(w / 2, 22, '%s - page %d of %d' % (text, i + 1, n)); c.save(); buf.seek(0)
        pg.merge_page(PdfReader(buf).pages[0]); wr.add_page(pg)
    wr.write(str(pdf))
PKGS = ['PKG_FULL', 'PKG_RESTRICTED', 'PKG_ALLOW']
def build(name, product, keep, drop, pkgs=(), outdir='docs'):
    t = src
    for m in PKGS:   # package blocks: kept (markers removed) only in the manuals of the packages that have the feature
        t = re.sub(r'<!--/?%s-->' % m, '', t) if m in pkgs else re.sub(r'<!--%s-->.*?<!--/%s-->\n?' % (m, m), '', t, flags=re.S)
    t = re.sub(r'<!--%s-->.*?<!--/%s-->' % (drop, drop), '', t, flags=re.S)
    t = re.sub(r'<!--/?%s-->' % keep, '', t)
    t = t.replace('{{PRODUCT}}', product).replace('{{BUILD}}', tag)
    body = markdown.markdown(t, extensions=['tables', 'sane_lists'])
    page = '<!DOCTYPE html><html><head><meta charset="utf-8"><title>%s Manual</title><style>%s</style></head><body>%s</body></html>' % (html.escape(product), CSS, body)
    (root / outdir).mkdir(exist_ok=True); h = root / outdir / (name + '.html'); h.write_text(page, encoding='utf-8')
    pdf = root / outdir / (name + '.pdf')
    subprocess.run(['wkhtmltopdf', '--quiet', '--enable-local-file-access', '-s', 'A4', '-T', '16mm', '-B', '18mm', '-L', '16mm', '-R', '16mm',
                    str(h), str(pdf)], check=True)
    h.unlink()
    footer(pdf, '%s Manual - build %s' % (product, tag))
    print(pdf.name, pdf.stat().st_size // 1024, 'KB')
# one manual per package (the packaging script copies the right one into each zip under the standard name)
build('T8-VoiceOfDestructionPro-Manual', 'T8-VoiceOfDestruction Pro', 'VOICE', 'FRAME')
build('T8-FrameOfDestruction-Manual-full_unrestricted', 'T8-FrameOfDestruction', 'FRAME', 'VOICE', ('PKG_FULL', 'PKG_ALLOW'), 'docs-private')   # the unrestricted package is private only: its manual goes to docs-private (not in git, not in the public source zip)
build('T8-FrameOfDestruction-Manual-offline_frames_only', 'T8-FrameOfDestruction', 'FRAME', 'VOICE', ())
build('T8-FrameOfDestruction-Manual-restricted_online_use', 'T8-FrameOfDestruction', 'FRAME', 'VOICE', ('PKG_RESTRICTED', 'PKG_ALLOW'))
