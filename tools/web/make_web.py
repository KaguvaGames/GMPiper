"""Makes extensions/GMPiper/GMPiper.js: the WebAssembly module (deflated, base64), tools/web/bridge.js and one function per export.

    python tools/web/make_web.py <GMPiper.wasm>   writes GMPiper.js (tools/web/build_wasm.sh calls it)"""
import base64, gzip, pathlib, re, sys, zlib

ROOT = pathlib.Path(__file__).resolve().parents[2]
EXT = ROOT / 'source/GMPiper_gml/extensions/GMPiper'


def exports():
    text = (EXT / 'source/code_gen/native/GMPiperInternal_exports.h').read_text(encoding='utf-8')
    for ret, name, params in re.findall(r'^GMEXPORT (double|char\*) (__EXT_NATIVE__\w+)\((.*?)\);', text, re.M):
        params = [p.strip().rsplit(' ', 1) for p in params.split(',') if p.strip()]
        yield ret, name, [(t, n) for t, n in params]


def texts(params):
    return sum(t == 'char*' and n != '__ret_buffer' for t, n in params)


def function(ret, name, params):
    if name.endswith('_queue_buffer'):
        return f'function {name}(b, n) {{ return GMPiper_wasm.queue(b, n); }}'
    names = [n for _, n in params]
    none = "''" if ret == 'char*' else '-5' if name.endswith('_get_availability') else '0'
    if names[:1] == ['__arg_buffer']:
        sig = 'b, n, r, m' if '__ret_buffer' in names else 'b, n'
        assert ret == 'double'
        writes = 'true' if name.endswith('_read') else 'false'  # into the game's buffer
        return f'function {name}({sig}) {{ var e = GMPiper_wasm.exports(); return e === null ? -5 : GMPiper_wasm.packed(e.{name}, {writes}, {sig}); }}'
    has_ret = '__ret_buffer' in names
    js, call = [], []
    for i, (t, n) in enumerate(params):
        v = chr(97 + i)
        js.append(v)
        call.append('GMPiper_wasm.ret()' if n == '__ret_buffer' else f'GMPiper_wasm.text({v}, {texts(params[:i])})' if t == 'char*' else v if n.startswith('__ret') else f'GMPiper_wasm.num({v})')
    expr = f'GMPiper_wasm.exports().{name}({", ".join(call)})'
    if ret == 'char*':
        expr = f'GMPiper_wasm.string({expr})'
    if has_ret:
        body = f'var v = {expr}; GMPiper_wasm.result({js[-2]}, {js[-1]}); return v;'
    else:
        body = f'return {expr};'
    return f'function {name}({", ".join(js)}) {{ if (!GMPiper_wasm.ready()) return {none}; {body} }}'


def make(wasm):
    data = pathlib.Path(wasm).read_bytes()
    out = (ROOT / 'tools/web/bridge.js').read_text(encoding='utf-8')
    out += '\n'.join(function(*e) for e in exports())
    packer = zlib.compressobj(9, zlib.DEFLATED, -15)
    packed = packer.compress(data) + packer.flush()
    out += "\n\nGMPiper_wasm.load('" + base64.b64encode(packed).decode() + f"', {len(data)});\n"
    (EXT / 'GMPiper.js').write_text(out, encoding='utf-8', newline='\n')
    print(f'GMPiper.js: {len(out) / 1024:.0f} KB, {len(gzip.compress(out.encode(), 9)) / 1024:.0f} KB gzipped '
          f'(wasm alone {len(data) / 1024:.0f} KB, {len(gzip.compress(data, 9)) / 1024:.0f} KB gzipped)')


if __name__ == '__main__':
    make(sys.argv[1])
