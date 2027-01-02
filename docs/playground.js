import createShabcModule from './shabc.js';
import createShabVmModule from './shab.js';

const $src = document.getElementById('src');
const $run = document.getElementById('run');
const $ir  = document.getElementById('ir');
const $out = document.getElementById('output');

async function compile(src) {
    let log = '';
    const mod = await createShabcModule({
        noInitialRun: true,
        print:    (s) => { log += s + '\n'; },
        printErr: (s) => { log += s + '\n'; },
    });
    try {
        try { mod.FS.mkdir('/work'); } catch (_) {}
        mod.FS.writeFile('/work/in.shab', src);
        mod.callMain(['/work/in.shab', '-o', '/work/out.ir']);
    } catch (e) {
        if (!e || e.name !== 'ExitStatus') {
            return { error: 'shabc internal error: ' + e };
        }
    }
    try {
        const ir = mod.FS.readFile('/work/out.ir', { encoding: 'utf8' });
        return { ir };
    } catch (_) {
        return { error: log.trim() || 'compilation failed' };
    }
}

async function execute(ir) {
    let out = '';
    const mod = await createShabVmModule({
        noInitialRun: true,
        print:    (s) => { out += s + '\n'; },
        printErr: (s) => { out += s + '\n'; },
    });
    try {
        try { mod.FS.mkdir('/work'); } catch (_) {}
        mod.FS.writeFile('/work/out.ir', ir);
        mod.callMain(['/work/out.ir']);
    } catch (e) {
        if (!e || e.name !== 'ExitStatus') {
            return { error: 'shab internal error: ' + e };
        }
    }
    out = out.split('\n')
        .filter(line => !/^(Compile-time architecture|Kernel system|Kernel machine|Execution complete):/.test(line))
        .join('\n');
    return { out };
}


function foldIR(ir) {
    return ir
        .replace(/(?:^push r\d+$\n?){3,}/gm, (m) => {
            const nums = [...m.matchAll(/push r(\d+)/g)].map(x => +x[1]);
            return `push r${Math.min(...nums)}..r${Math.max(...nums)}\n`;
        })
        .replace(/(?:^pop r\d+$\n?){3,}/gm, (m) => {
            const nums = [...m.matchAll(/pop r(\d+)/g)].map(x => +x[1]);
            return `pop r${nums[0]}..r${nums[nums.length-1]}\n`;
        });
}

async function onClick() {
    $run.disabled = true;
    $ir.textContent = '';
    $out.textContent = '';
    $out.classList.remove('err');
    try {
        const c = await compile($src.value);
        if (c.error) { $out.textContent = c.error; $out.classList.add('err'); return; }
        $ir.textContent = foldIR(c.ir);
        const r = await execute(c.ir);
        if (r.error) { $out.textContent = r.error; $out.classList.add('err'); }
        else         { $out.textContent = r.out || '(no output)'; }
    } catch (e) {
        $out.textContent = 'internal error: ' + (e && e.message || e);
        $out.classList.add('err');
        console.error(e);
    } finally {
        $run.disabled = false;
    }
}

$run.addEventListener('click', onClick);
$run.disabled = false;
