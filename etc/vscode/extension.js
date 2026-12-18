// Highlights the API of the environments of an Atmos program.
//
// Port of etc/vim/autoload/atmos/env.vim as a VS Code semantic tokens provider:
// walks up from the current file to find <name>.cfg / main.cfg, reads
// `env = [...]`, parses the pinned table (`pin name = [...]`) and fields of
// each env.atm, and highlights `name` and valid `name.field` paths so that
// typos stand out.

'use strict';

const fs = require('fs');
const os = require('os');
const path = require('path');

const TOKEN_TYPES = ['namespace', 'function'];
const TYPE_ENV = 0;
const TYPE_API = 1;

const apiCache = new Map(); // file -> { mtimeMs, api }

function isReadableFile(p) {
    try {
        return fs.statSync(p).isFile();
    } catch (_) {
        return false;
    }
}

function isDir(p) {
    try {
        return fs.statSync(p).isDirectory();
    } catch (_) {
        return false;
    }
}

function expandHome(p) {
    if (p === '~') {
        return os.homedir();
    }
    if (p.startsWith('~/') || p.startsWith('~\\')) {
        return path.join(os.homedir(), p.slice(2));
    }
    return p;
}

// The .cfg files that apply to the file, nearest first.
function findCfgs(filePath) {
    let dir = path.dirname(path.resolve(filePath));
    const base = path.basename(filePath, path.extname(filePath));
    const ret = [];
    while (true) {
        for (const c of [path.join(dir, base + '.cfg'), path.join(dir, 'main.cfg')]) {
            if (isReadableFile(c) && !ret.includes(c)) {
                ret.push(c);
            }
        }
        if (ret.length > 0 || isDir(path.join(dir, '.git'))) {
            break;
        }
        const up = path.dirname(dir);
        if (up === dir) {
            break;
        }
        dir = up;
    }
    return ret;
}

// The paths in `env = [...]` of a .cfg, relative to its directory.
function parseEnvPaths(cfgPath) {
    let text;
    try {
        text = fs.readFileSync(cfgPath, 'utf8');
    } catch (_) {
        return [];
    }
    const stripped = text
        .split(/\r?\n/)
        .map(l => l.replace(/;;.*/, ''))
        .join(' ');
    const m = stripped.match(/\benv\s*=\s*\[([^\]]*)\]/);
    if (!m) {
        return [];
    }
    const ret = [];
    const re = /"([^"]*)"/g;
    let q;
    while ((q = re.exec(m[1])) !== null) {
        ret.push(q[1]);
    }
    return ret;
}

// The env.atm of an environment, or null.
function resolveEnvFile(cfgDir, envPath, extraDirs) {
    const clean = envPath.replace(/\/+$/, '');
    const base = path.isAbsolute(clean) ? clean : path.resolve(cfgDir, clean);
    const candidate = path.join(base, 'env.atm');
    if (isReadableFile(candidate)) {
        return candidate;
    }
    const name = path.basename(clean);
    for (const d of extraDirs) {
        const f = path.join(expandHome(d), name, 'env.atm');
        if (isReadableFile(f)) {
            return f;
        }
    }
    return null;
}

// The fields of a table that opens at lines[startIdx] and closes at a `]` in
// the first column, at any depth (4 spaces per level), under path `pre`.
function parseTableFields(lines, startIdx, pre) {
    const ret = [];
    const stack = [];
    for (let j = startIdx + 1; j < lines.length; j++) {
        const l = lines[j];
        if (l.startsWith(']')) {
            break;
        }
        const m = l.match(/^( *)([A-Za-z_][A-Za-z0-9_]*)\s*=[^=>]/);
        if (!m || m[1].length % 4 !== 0) {
            continue;
        }
        const d = m[1].length / 4;
        if (d < 1 || d - 1 > stack.length) {
            continue;
        }
        stack.length = d > 1 ? d - 1 : 0;
        ret.push([...pre, ...stack, m[2]].join('.'));
        if (/=\s*\[\s*(?:;;.*)?$/.test(l)) {
            stack.push(m[2]);
        }
    }
    return ret;
}

// { name, fields } of an env.atm, or null when it pins no table.
function parseEnvApi(envFile) {
    let stat;
    try {
        stat = fs.statSync(envFile);
    } catch (_) {
        return null;
    }
    const cached = apiCache.get(envFile);
    if (cached && cached.mtimeMs === stat.mtimeMs) {
        return cached.api;
    }
    let lines;
    try {
        lines = fs.readFileSync(envFile, 'utf8').split(/\r?\n/);
    } catch (_) {
        return null;
    }
    let api = null;
    const pinIdx = lines.findIndex(l => /^pin\s+[A-Za-z_][A-Za-z0-9_]*\s*=\s*\[/.test(l));
    if (pinIdx >= 0) {
        const name = lines[pinIdx].match(/^pin\s+([A-Za-z_][A-Za-z0-9_]*)/)[1];
        const fields = new Set(parseTableFields(lines, pinIdx, []));
        const re = new RegExp(
            '^\\s*(?:set\\s+|(?:val\\s+|var\\s+)?func\\s+)' +
            name +
            '\\.([A-Za-z0-9_.]+)\\s*(?:=|:|\\()'
        );
        for (let k = 0; k < lines.length; k++) {
            const m = lines[k].match(re);
            if (m) {
                const f = m[1];
                fields.add(f);
                if (/^set\s.*=\s*\[\s*(?:;;.*)?$/.test(lines[k])) {
                    for (const sub of parseTableFields(lines, k, f.split('.'))) {
                        fields.add(sub);
                    }
                }
            }
        }
        api = {
            name,
            fields: Array.from(fields).sort((a, b) => b.length - a.length),
        };
    }
    apiCache.set(envFile, { mtimeMs: stat.mtimeMs, api });
    return api;
}

// All environment APIs active for `filePath`.
function getEnvApis(filePath, extraDirs) {
    const files = new Set();
    if (path.basename(filePath) === 'env.atm') {
        files.add(path.resolve(filePath));
    }
    const fallbackNames = [];
    for (const cfg of findCfgs(filePath)) {
        const cfgDir = path.dirname(cfg);
        for (const p of parseEnvPaths(cfg)) {
            if (p === 'clock') {
                continue;
            }
            const f = resolveEnvFile(cfgDir, p, extraDirs);
            if (f) {
                files.add(f);
            } else {
                const clean = p.replace(/\/+$/, '');
                const n = path.basename(clean).replace(/^env-/, '');
                if (/^[A-Za-z_][A-Za-z0-9_]*$/.test(n)) {
                    fallbackNames.push(n);
                }
            }
        }
    }
    const ret = [];
    const seen = new Set();
    for (const f of Array.from(files).sort()) {
        const api = parseEnvApi(f);
        if (api && !seen.has(api.name)) {
            seen.add(api.name);
            ret.push(api);
        }
    }
    for (const n of fallbackNames) {
        if (!seen.has(n)) {
            seen.add(n);
            ret.push({ name: n, fields: [] });
        }
    }
    return ret;
}

// Scans Atmos source text outside comments, strings, bytes, and native blocks,
// calling `onToken(line, col, length, type)` for every env name and valid field.
function scanEnvTokens(text, apis, onToken) {
    const byName = new Map(apis.map(a => [a.name, a]));
    const n = text.length;
    let i = 0;
    let line = 0;
    let lineStart = 0;

    function advance(count) {
        for (let k = 0; k < count && i < n; k++, i++) {
            if (text[i] === '\n') {
                line++;
                lineStart = i + 1;
            }
        }
    }

    function skipDelimited(delim) {
        advance(delim.length);
        const end = text.indexOf(delim, i);
        if (end < 0) {
            advance(n - i);
        } else {
            advance(end - i + delim.length);
        }
    }

    while (i < n) {
        const ch = text[i];

        if (ch === '\n') {
            advance(1);
            continue;
        }

        // Comments: ;;;...;;; or ;;...\n
        if (ch === ';' && text[i + 1] === ';') {
            if (text[i + 2] === ';') {
                let len = 3;
                while (text[i + len] === ';') len++;
                skipDelimited(';'.repeat(len));
            } else {
                const nl = text.indexOf('\n', i);
                advance(nl < 0 ? n - i : nl - i);
            }
            continue;
        }

        // Strings: """...""" (odd >= 3) or "..." (single line)
        if (ch === '"') {
            if (text[i + 1] === '"' && text[i + 2] === '"') {
                let len = 3;
                while (text[i + len] === '"') len++;
                if (len % 2 === 0) len--;
                skipDelimited('"'.repeat(len));
            } else if (text[i + 1] === '"') {
                advance(2);
            } else {
                advance(1);
                while (i < n && text[i] !== '\n') {
                    if (text[i] === '\\') {
                        advance(text[i + 1] === '\n' ? 1 : 2);
                    } else if (text[i] === '"') {
                        advance(1);
                        break;
                    } else {
                        advance(1);
                    }
                }
            }
            continue;
        }

        // Byte literals: 'a', '\n', '\x41'
        if (ch === "'") {
            advance(1);
            if (text[i] === '\\') {
                advance(text[i + 1] === '\n' ? 1 : 2);
            }
            while (i < n && text[i] !== "'" && text[i] !== '\n') {
                advance(1);
            }
            if (text[i] === "'") {
                advance(1);
            }
            continue;
        }

        // Native blocks: ```...``` (odd >= 3) or `...` (single line)
        if (ch === '`') {
            if (text[i + 1] === '`' && text[i + 2] === '`') {
                let len = 3;
                while (text[i + len] === '`') len++;
                if (len % 2 === 0) len--;
                skipDelimited('`'.repeat(len));
            } else if (text[i + 1] === '`') {
                advance(2);
            } else {
                advance(1);
                while (i < n && text[i] !== '`' && text[i] !== '\n') {
                    advance(1);
                }
                if (text[i] === '`') {
                    advance(1);
                }
            }
            continue;
        }

        // Identifiers (skip tags :x and fields after '.')
        if (/[A-Za-z_]/.test(ch)) {
            const prev = i > 0 ? text[i - 1] : '';
            const start = i;
            const col = i - lineStart;
            let end = i + 1;
            while (end < n && /[A-Za-z0-9_]/.test(text[end])) {
                end++;
            }
            const word = text.slice(start, end);
            const api = (prev !== '.' && prev !== ':') ? byName.get(word) : null;
            if (api && text[end] === '.' && /[A-Za-z_]/.test(text[end + 1] || '')) {
                onToken(line, col, word.length, TYPE_ENV);
                // Match the longest field path after `name.`
                const restStart = end + 1;
                let restEnd = restStart;
                while (restEnd < n && /[A-Za-z0-9_.]/.test(text[restEnd])) {
                    restEnd++;
                }
                const rest = text.slice(restStart, restEnd);
                for (const field of api.fields) {
                    if (
                        rest === field ||
                        (rest.startsWith(field) && !/[A-Za-z0-9_]/.test(rest[field.length]))
                    ) {
                        let offset = restStart - lineStart;
                        for (const seg of field.split('.')) {
                            onToken(line, offset, seg.length, TYPE_API);
                            offset += seg.length + 1;
                        }
                        i = restStart + field.length;
                        break;
                    }
                }
                if (i === start) {
                    i = end;
                }
                continue;
            }
            i = end;
            continue;
        }

        advance(1);
    }
}

function activate(context) {
    const vscode = require('vscode');
    const legend = new vscode.SemanticTokensLegend(TOKEN_TYPES);
    const emitter = new vscode.EventEmitter();

    const provider = {
        onDidChangeSemanticTokens: emitter.event,
        provideDocumentSemanticTokens(document) {
            const cfg = vscode.workspace.getConfiguration('atmos', document.uri);
            if (!cfg.get('highlightEnv', true)) {
                return null;
            }
            if (document.uri.scheme !== 'file') {
                return null;
            }
            const extraDirs = cfg.get('envDirs', []);
            const apis = getEnvApis(document.uri.fsPath, extraDirs);
            if (apis.length === 0) {
                return null;
            }
            const builder = new vscode.SemanticTokensBuilder(legend);
            scanEnvTokens(document.getText(), apis, (line, col, len, type) => {
                builder.push(line, col, len, type, 0);
            });
            return builder.build();
        },
    };

    context.subscriptions.push(
        emitter,
        vscode.languages.registerDocumentSemanticTokensProvider(
            { language: 'atmos' },
            provider,
            legend
        ),
        vscode.workspace.onDidSaveTextDocument(doc => {
            const name = path.basename(doc.uri.fsPath || '');
            if (name.endsWith('.cfg') || name === 'env.atm') {
                apiCache.clear();
                emitter.fire();
            }
        }),
        vscode.workspace.onDidChangeConfiguration(e => {
            if (e.affectsConfiguration('atmos')) {
                apiCache.clear();
                emitter.fire();
            }
        })
    );
}

function deactivate() {}

module.exports = {
    activate,
    deactivate,
    // Exported for local unit testing
    _internal: {
        findCfgs,
        parseEnvPaths,
        resolveEnvFile,
        parseTableFields,
        parseEnvApi,
        getEnvApis,
        scanEnvTokens,
        TYPE_ENV,
        TYPE_API,
    },
};
