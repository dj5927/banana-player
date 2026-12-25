import { html, useState, useEffect, useRef } from '../vendor/htm-preact-standalone.module.js';
import { C, settle } from './connection.js';
import { set, store, useStore, parseRoute } from './store.js';
import { replaceHist } from './router.js';
import { openSSE, refreshState } from './events.js';
import { errMsg, fetchT, get, post } from './api.js';
import { Banner, HandheldArt, useTick } from './components.js';
import { fmtTime, touchOnly } from './util.js';
import { Icon } from './icons.js';
import { claimTab, otherTabHas } from './onetab.js';

/* ================= login ================= */
async function afterLogin() {
	settle();
	// one tab at a time: another tab of this browser has it, and this one asks "Switch here?" (onetab.js)
	const taken = await otherTabHas();
	set({ authed: true, signedOut: '', loginNote: '', signingIn: false, conn: 'ok', reconnecting: false, downReason: '', route: parseRoute(), elsewhere: taken });
	C.okAt = Date.now();
	await refreshState();
	if (!taken) { openSSE(); loadExtras(); claimTab(); }
	pingBoot();
}
// the player's start id, to tell a restart from a reconnect
export async function pingBoot() { try { const { r } = await fetchT('/api/ping', { cache: 'no-store' }, 4000); C.boot = r.headers.get('X-BP-Boot') || C.boot; } catch (e) {} }
// a link with the PIN opened while the page is open: sign in with it, the PIN gone from the address
export async function pinFromHash() {
	const m = location.hash.match(/^#pin=([A-Za-z0-9]{4})$/);
	replaceHist(null, location.pathname + location.search + (store.authed ? '#/home' : ''));
	if (!m) return;
	if (store.authed) { set({ route: parseRoute() }); return; }
	set({ authed: false, signingIn: true, route: parseRoute() });
	try { await post('/api/login', { pin: m[1] }); await afterLogin(); }
	catch (e) { set({ signingIn: false, loginNote: e.status === 401 ? 'This QR code is out of date. Enter the PIN shown on your handheld.' : errMsg(e) }); }
}
export async function loadExtras() {
	try { set({ eq: (await get('/api/eq')).presets }); } catch (e) {}
	try { const r = (await get('/api/roots')).roots; set({ roots: r }); } catch (e) {}
}

export function Login() {
	const s = useStore();
	const [chars, setChars] = useState(['', '', '', '']), [status, setStatus] = useState('idle'), [msg, setMsg] = useState(''), [lockEnd, setLockEnd] = useState(0), [shake, setShake] = useState(0);
	const refs = useRef([]);
	useTick(1000, !!lockEnd);
	const left = lockEnd ? Math.max(0, Math.ceil((lockEnd - Date.now()) / 1000)) : 0;
	useEffect(() => { if (lockEnd && !left) { setLockEnd(0); setStatus('idle'); setMsg(''); setTimeout(() => refs.current[0] && refs.current[0].focus(), 0); } });
	useEffect(() => { if (!s.signingIn && refs.current[0] && !touchOnly) refs.current[0].focus(); }, [s.signingIn]);
	const locked = !!lockEnd && left > 0;
	async function submit(arr) {
		setStatus('busy'); setMsg('Signing in…');
		try { await post('/api/login', { pin: arr.join('') }); await afterLogin(); }
		catch (e) {
			const b = e.body || {};
			setChars(['', '', '', '']);
			if (b.retryAfter > 0) { setLockEnd(Date.now() + b.retryAfter * 1000); setStatus('locked'); setMsg(''); return; }
			if (e.status === 401) { setStatus('wrong'); setShake(x => x + 1); setMsg("That's not the PIN. " + plural(b.left == null ? 0 : b.left, 'try', 'tries') + ' left.'); }
			else { setStatus('idle'); setMsg(errMsg(e)); }
			setTimeout(() => refs.current[0] && refs.current[0].focus(), 0);
		}
	}
	const clean = v => v.toUpperCase().replace(/[^A-Z0-9]/g, '');
	function input(i, e) {
		const v = clean(e.target.value);
		if (!v) { const a = chars.slice(); a[i] = ''; setChars(a); return; }
		const a = chars.slice(); let j = i;
		for (const c of v) { if (j < 4) a[j++] = c; }
		setChars(a); setStatus('idle'); setMsg('');
		const next = Math.min(j, 3);
		if (refs.current[next]) refs.current[next].focus();
		if (a.every(Boolean)) submit(a);
	}
	function keydown(i, e) {
		if (e.key === 'Backspace' && !chars[i] && i > 0) { e.preventDefault(); const a = chars.slice(); a[i - 1] = ''; setChars(a); refs.current[i - 1].focus(); }
		if (e.key === 'ArrowLeft' && i > 0) refs.current[i - 1].focus();
		if (e.key === 'ArrowRight' && i < 3) refs.current[i + 1].focus();
	}
	function paste(e) { e.preventDefault(); const v = clean((e.clipboardData || window.clipboardData).getData('text')).slice(0, 4); if (!v) return; const a = ['', '', '', '']; [...v].forEach((c, i) => a[i] = c); setChars(a); if (a.every(Boolean)) submit(a); else refs.current[v.length].focus(); }
	const busy = status === 'busy' || s.signingIn;
	const dis = busy || locked;
	return html`<main class="login"><div class="signin">
		<div class="brand"><img src="/logo.png" alt="" width="64" height="64" />바나나플레이어</div>
		${s.signedOut === 'pin' && html`<${Banner} cls="info" title="게임기에서 새 PIN을 생성하여 로그아웃됐습니다." />`}
		${s.signedOut === 'expired' && html`<${Banner} cls="info" title="로그아웃되었습니다. PIN을 입력하세요." />`}
		${s.loginNote && html`<${Banner} cls="info" title=${s.loginNote} />`}
		<div class="box surface how"><${HandheldArt} mode="qr" /><div><div class="kicker y">가장 빠른 방법</div><div class="t">게임기의 QR 코드 스캔</div><p>휴대폰 카메라로 하단 화면의 QR 코드를 스캔하면 로그인됩니다.</p></div></div>
		<div class="or" aria-hidden="true">또는 PIN 입력</div>
		<div class="pin ${status === 'wrong' ? 'wrong' : ''} ${busy ? 'busy' : ''} ${shake && status === 'wrong' ? 'shake' : ''}" key=${shake} role="group" aria-label="PIN">
			${chars.map((c, i) => html`<input ref=${r => refs.current[i] = r} class=${c ? 'filled' : ''} value=${c} disabled=${dis} inputmode="text" autocomplete=${i ? 'off' : 'one-time-code'} autocapitalize="characters" autocorrect="off" spellcheck="false" maxlength=${i === 0 ? 4 : 2}
				aria-label=${'PIN character ' + (i + 1)} onInput=${e => input(i, e)} onKeyDown=${e => keydown(i, e)} onPaste=${paste} onFocus=${e => e.target.select()} />`)}
		</div>
		<div class="msg ${status === 'wrong' || locked ? 'err' : 'dim'}" aria-live="polite">${s.signingIn ? 'Signing in…' : locked ? 'Too many tries. Try again in ' + fmtTime(left) + '.' : msg}</div>
		<p class="help">On the handheld: <span class="key">시작</span> › Settings › Web dashboard</p>
		<p class="lnote"><${Icon} n="lock" k=${1} />암호화되지 않은 연결입니다. 집 Wi-Fi에서만 사용하세요.</p>
	</div></main>`;
}

