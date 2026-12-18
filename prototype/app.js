/* ============================================================
   VOCAL MATCHER v2 — UI layer
   ------------------------------------------------------------
   The UI (DOM, CSS, layout) is unchanged from the v2 prototype.
   State now lives in VM.store (js/store.js); parameters are
   defined in js/params.js; presets in js/presets.js; real
   analysis / DSP / match in js/analysis.js, js/dsp.js,
   js/match.js. This file only renders state and forwards input.
   ============================================================ */

(() => {
  'use strict';

  const $  = (sel, root = document) => root.querySelector(sel);
  const $$ = (sel, root = document) => Array.from(root.querySelectorAll(sel));

  /* ==========================================================
     IDLE ANIMATION (decorative only — NOT a measurement).
     Shown in a spectrum well until a real file is loaded there.
     ========================================================== */
  const SimulatedAudio = (() => {
    const bands = 56;

    function generateSpectrum(seed = Math.random()) {
      const out = [];
      const f1 = 0.18 + seed * 0.05;
      const f2 = 0.42 + seed * 0.10;
      const f3 = 0.70 + seed * 0.08;
      for (let i = 0; i < bands; i++) {
        const nx = i / (bands - 1);
        const g = (c, w, a) => a * Math.exp(-Math.pow((nx - c) / w, 2));
        let v = 0.15
              + g(f1, 0.10, 0.65)
              + g(f2, 0.13, 0.55)
              + g(f3, 0.09, 0.30)
              + Math.random() * 0.08;
        out.push(Math.min(1, v));
      }
      return out;
    }

    function generateStats(seed = Math.random()) {
      return {
        rms:   -20 + seed * 6,
        crest: 8 + seed * 5,
        lufs:  -16 + seed * 4
      };
    }

    return { generateSpectrum, generateStats, bands };
  })();

  /* ==========================================================
     VMKNOB
     ========================================================== */
  class VMKnob {
    constructor(el, opts = {}) {
      this.el = el;
      this.min = opts.min ?? 0;
      this.max = opts.max ?? 1;
      this.value = opts.value ?? 0.5;
      this.defaultValue = opts.defaultValue ?? opts.value ?? 0.5;
      this.unit = opts.unit ?? '';
      this.format = opts.format || ((v) => `${v.toFixed(2)}${this.unit ? ' ' + this.unit : ''}`);
      this.onChange = opts.onChange || (() => {});
      this.onStart = opts.onStart || (() => {});  // gesture start (undo coalescing)
      this.onEnd = opts.onEnd || (() => {});      // gesture end
      this.dragging = false;
      this._startY = 0;
      this._startValue = 0;
      this._uid = 'k' + Math.random().toString(36).slice(2, 8);

      this._build();
      this._render();
      this._bind();
    }

    _build() {
      const NS = 'http://www.w3.org/2000/svg';
      const svg = document.createElementNS(NS, 'svg');
      svg.setAttribute('viewBox', '0 0 48 48');

      const defs = document.createElementNS(NS, 'defs');
      const grad = document.createElementNS(NS, 'radialGradient');
      grad.setAttribute('id', 'knobBodyGrad-' + this._uid);
      grad.setAttribute('cx', '35%');
      grad.setAttribute('cy', '28%');
      grad.setAttribute('r', '80%');
      const s1 = document.createElementNS(NS, 'stop');
      s1.setAttribute('offset', '0%');   s1.setAttribute('stop-color', '#343A44');
      const s2 = document.createElementNS(NS, 'stop');
      s2.setAttribute('offset', '100%'); s2.setAttribute('stop-color', '#15181D');
      grad.appendChild(s1); grad.appendChild(s2);
      defs.appendChild(grad);
      svg.appendChild(defs);

      const track = document.createElementNS(NS, 'path');
      track.setAttribute('class', 'knob-track');
      track.setAttribute('stroke-width', '3');
      track.setAttribute('stroke-linecap', 'round');
      track.setAttribute('d', this._arcPath(24, 24, 36, 135, 405));
      svg.appendChild(track);

      const valueArc = document.createElementNS(NS, 'path');
      valueArc.setAttribute('class', 'knob-value');
      valueArc.setAttribute('stroke-width', '3');
      valueArc.setAttribute('stroke-linecap', 'round');
      svg.appendChild(valueArc);
      this._valueArc = valueArc;

      const body = document.createElementNS(NS, 'circle');
      body.setAttribute('class', 'knob-body');
      body.setAttribute('cx', '24'); body.setAttribute('cy', '24'); body.setAttribute('r', '13');
      body.style.fill = `url(#knobBodyGrad-${this._uid})`;
      svg.appendChild(body);

      const hi = document.createElementNS(NS, 'ellipse');
      hi.setAttribute('class', 'knob-highlight');
      hi.setAttribute('cx', '20'); hi.setAttribute('cy', '17');
      hi.setAttribute('rx', '8');  hi.setAttribute('ry', '5');
      svg.appendChild(hi);

      const pointer = document.createElementNS(NS, 'line');
      pointer.setAttribute('class', 'knob-pointer');
      pointer.setAttribute('x1', '24'); pointer.setAttribute('y1', '13');
      pointer.setAttribute('x2', '24'); pointer.setAttribute('y2', '17');
      svg.appendChild(pointer);
      this._pointer = pointer;

      const tip = document.createElement('div');
      tip.className = 'vmknob-tooltip';

      this.el.appendChild(svg);
      this.el.appendChild(tip);
      this._tip = tip;

      this.el.setAttribute('role', 'slider');
      this.el.setAttribute('aria-valuemin', String(this.min));
      this.el.setAttribute('aria-valuemax', String(this.max));
      this.el.setAttribute('aria-valuenow', String(this.value));
      this.el.tabIndex = 0;
    }

    _arcPath(cx, cy, r, startDeg, endDeg) {
      const start = this._polar(cx, cy, r, startDeg);
      const end = this._polar(cx, cy, r, endDeg);
      const large = (endDeg - startDeg) > 180 ? 1 : 0;
      return `M ${start.x} ${start.y} A ${r} ${r} 0 ${large} 1 ${end.x} ${end.y}`;
    }

    _polar(cx, cy, r, deg) {
      const rad = (deg - 90) * Math.PI / 180;
      return { x: cx + r * Math.cos(rad), y: cy + r * Math.sin(rad) };
    }

    _render() {
      const t = (this.value - this.min) / (this.max - this.min);
      const clamped = Math.max(0, Math.min(1, t));
      const startDeg = 135;
      const endDeg = 135 + 270 * clamped;

      if (clamped <= 0.0001) {
        this._valueArc.setAttribute('d', '');
      } else {
        this._valueArc.setAttribute('d', this._arcPath(24, 24, 36, startDeg, endDeg));
      }

      const pointerDeg = 135 + 270 * clamped - 90;
      this._pointer.setAttribute('transform', `rotate(${pointerDeg} 24 24)`);

      const txt = this.format(this.value);
      this._tip.textContent = txt;
      this.el.setAttribute('aria-valuenow', String(this.value));
      this.el.setAttribute('aria-valuetext', txt);
    }

    _bind() {
      const onDown = (e) => {
        e.preventDefault();
        this.dragging = true;
        this.el.classList.add('dragging');
        this._startY = e.clientY;
        this._startValue = this.value;
        this.onStart();
        window.addEventListener('mousemove', onMove);
        window.addEventListener('mouseup', onUp);
      };
      const onMove = (e) => {
        if (!this.dragging) return;
        const dy = this._startY - e.clientY;
        const range = this.max - this.min;
        const sens = e.shiftKey ? 0.0015 : 0.006;
        let next = this._startValue + dy * range * sens;
        next = Math.max(this.min, Math.min(this.max, next));
        this.value = next;
        this._render();
        this.onChange(this.value);
        this.el.dispatchEvent(new CustomEvent('knob-change', { detail: { value: this.value } }));
      };
      const onUp = () => {
        this.dragging = false;
        this.el.classList.remove('dragging');
        window.removeEventListener('mousemove', onMove);
        window.removeEventListener('mouseup', onUp);
        this.onEnd();
      };

      this.el.addEventListener('mousedown', onDown);

      this.el.addEventListener('touchstart', (e) => {
        if (e.touches.length !== 1) return;
        e.preventDefault();
        this.dragging = true;
        this.el.classList.add('dragging');
        this._startY = e.touches[0].clientY;
        this._startValue = this.value;
        this.onStart();
        const onMoveT = (ev) => {
          const dy = this._startY - ev.touches[0].clientY;
          const range = this.max - this.min;
          let next = this._startValue + dy * range * 0.006;
          next = Math.max(this.min, Math.min(this.max, next));
          this.value = next;
          this._render();
          this.onChange(this.value);
        };
        const onUpT = () => {
          this.dragging = false;
          this.el.classList.remove('dragging');
          window.removeEventListener('touchmove', onMoveT);
          window.removeEventListener('touchend', onUpT);
          this.onEnd();
        };
        window.addEventListener('touchmove', onMoveT, { passive: false });
        window.addEventListener('touchend', onUpT);
      }, { passive: false });

      this.el.addEventListener('wheel', (e) => {
        e.preventDefault();
        const dir = e.deltaY < 0 ? 1 : -1;
        const range = this.max - this.min;
        this.value = Math.max(this.min, Math.min(this.max, this.value + dir * range * 0.02));
        this._render();
        this.onChange(this.value);
      }, { passive: false });

      this.el.addEventListener('dblclick', () => {
        this.value = this.defaultValue;
        this._render();
        this.onChange(this.value);
      });

      this.el.addEventListener('keydown', (e) => {
        const range = this.max - this.min;
        if (e.key === 'ArrowUp' || e.key === 'ArrowRight') {
          e.preventDefault();
          this.value = Math.min(this.max, this.value + range * 0.02);
          this._render(); this.onChange(this.value);
        } else if (e.key === 'ArrowDown' || e.key === 'ArrowLeft') {
          e.preventDefault();
          this.value = Math.max(this.min, this.value - range * 0.02);
          this._render(); this.onChange(this.value);
        } else if (e.key === 'Home') {
          e.preventDefault(); this.value = this.min;
          this._render(); this.onChange(this.value);
        } else if (e.key === 'End') {
          e.preventDefault(); this.value = this.max;
          this._render(); this.onChange(this.value);
        }
      });
    }

    setValue(v, silent) {
      this.value = Math.max(this.min, Math.min(this.max, v));
      this._render();
      if (!silent) this.onChange(this.value);
    }

    getValue() { return this.value; }
  }

  /* ==========================================================
     SPECTRUM RENDERER
     ========================================================== */
  class SpectrumRenderer {
    constructor(canvas, opts = {}) {
      this.canvas = canvas;
      this.ctx = canvas.getContext('2d');
      this.color = opts.color || '#2E8BFF';
      this.glow = opts.glow || 'rgba(46,139,255,.5)';
      this.bars = SimulatedAudio.bands;
      this.data = new Array(this.bars).fill(0.2);
      this.target = SimulatedAudio.generateSpectrum();
      this.phase = Math.random() * Math.PI * 2;
      this.analyzing = false;
      this.real = null; // measured 0..1 bar heights once a file is analysed
      this._resizeObserver = new ResizeObserver(() => this._resize());
      this._resizeObserver.observe(canvas);
      this._resize();
      this._loop = this._loop.bind(this);
      requestAnimationFrame(this._loop);
    }

    /** Show a MEASURED spectrum (array of 0..1, one per bar). null returns to the idle animation. */
    setRealData(arr) {
      this.real = arr ? arr.slice(0, this.bars) : null;
      this.target = this.real ? this.real.slice() : SimulatedAudio.generateSpectrum();
    }

    _resize() {
      const dpr = window.devicePixelRatio || 1;
      const rect = this.canvas.getBoundingClientRect();
      if (rect.width === 0 || rect.height === 0) return;
      this.canvas.width = Math.floor(rect.width * dpr);
      this.canvas.height = Math.floor(rect.height * dpr);
      this.ctx.setTransform(dpr, 0, 0, dpr, 0, 0);
      this.w = rect.width;
      this.h = rect.height;
    }

    _loop(t) {
      this._render(t);
      requestAnimationFrame(this._loop);
    }

    _render(t) {
      if (!this.w || !this.h) this._resize();
      if (!this.w || !this.h) return;

      const ctx = this.ctx;
      ctx.clearRect(0, 0, this.w, this.h);

      const now = t * 0.001;

      if (!this.real && Math.random() < 0.035) {
        const idx = Math.floor(Math.random() * this.bars);
        const arch = Math.sin((idx / this.bars) * Math.PI);
        this.target[idx] = (0.15 + Math.random() * 0.75) * (0.4 + 0.6 * arch);
      }

      const speed = this.analyzing ? 0.35 : 0.14;
      for (let i = 0; i < this.bars; i++) {
        this.data[i] += (this.target[i] - this.data[i]) * speed;
      }

      const barW = this.w / this.bars;
      const gap = 2;
      const bw = Math.max(1, barW - gap);

      const grad = ctx.createLinearGradient(0, this.h, 0, 0);
      grad.addColorStop(0,    'rgba(46,139,255,0.0)');
      grad.addColorStop(0.25, 'rgba(46,139,255,0.35)');
      grad.addColorStop(1,    this.color);

      ctx.save();
      ctx.shadowColor = this.glow;
      ctx.shadowBlur = 8;
      ctx.fillStyle = grad;

      for (let i = 0; i < this.bars; i++) {
        // idle animation uses a decorative arch envelope; measured data is drawn as measured (small breathe only)
        const env = this.real ? 1 : Math.sin((i / (this.bars - 1)) * Math.PI);
        const breathe = 0.5 + 0.5 * Math.sin(now * 1.1 + this.phase + i * 0.14);
        const h = this.real ? this.data[i] * (0.96 + 0.04 * breathe) * 0.92 + 0.02
          : (this.data[i] * 0.75 + 0.08) * env * (0.85 + 0.15 * breathe);
        const bh = Math.max(2, h * (this.h - 8));
        const x = i * barW + gap / 2;
        const y = this.h - bh - 4;

        this._roundRect(ctx, x, y, bw, bh, 2, 2, 0, 0);
        ctx.fill();
      }
      ctx.restore();

      ctx.fillStyle = 'rgba(255,255,255,0.05)';
      ctx.fillRect(0, this.h - 2, this.w, 1);
    }

    _roundRect(ctx, x, y, w, h, r1, r2, r3, r4) {
      ctx.beginPath();
      ctx.moveTo(x + r1, y);
      ctx.lineTo(x + w - r2, y);
      ctx.quadraticCurveTo(x + w, y, x + w, y + r2);
      ctx.lineTo(x + w, y + h - r3);
      ctx.quadraticCurveTo(x + w, y + h, x + w - r3, y + h);
      ctx.lineTo(x + r4, y + h);
      ctx.quadraticCurveTo(x, y + h, x, y + h - r4);
      ctx.lineTo(x, y + r1);
      ctx.quadraticCurveTo(x, y, x + r1, y);
      ctx.closePath();
    }

    setAnalyzing(flag) {
      this.analyzing = flag;
      if (flag) this.burst();
    }

    burst() {
      if (this.real) {
        // analysing animation on measured data: brief lift that settles back to the measurement
        this.target = this.real.map((v) => Math.min(1, v + (Math.random() < 0.35 ? 0.15 * Math.random() : 0)));
        setTimeout(() => { if (this.real) this.target = this.real.slice(); }, 450);
        return;
      }
      this.target = SimulatedAudio.generateSpectrum();
      for (let i = 0; i < this.bars; i++) {
        if (Math.random() < 0.35) {
          this.target[i] = Math.min(1, this.target[i] + 0.25 + Math.random() * 0.2);
        }
      }
    }

    destroy() { this._resizeObserver.disconnect(); }
  }

  /* ==========================================================
     MODULE VIZ
     ========================================================== */
  class ModuleViz {
    constructor(canvas, type, accentColor) {
      this.canvas = canvas;
      this.ctx = canvas.getContext('2d');
      this.type = type;
      this.t = 0;
      this.intensity = 0.5;
      this.accent = accentColor || '#2E8BFF';
      this._resizeObserver = new ResizeObserver(() => this._resize());
      this._resizeObserver.observe(canvas);
      this._resize();
      this._loop = this._loop.bind(this);
      requestAnimationFrame(this._loop);
    }

    _resize() {
      const dpr = window.devicePixelRatio || 1;
      const rect = this.canvas.getBoundingClientRect();
      if (rect.width === 0 || rect.height === 0) return;
      this.canvas.width = Math.floor(rect.width * dpr);
      this.canvas.height = Math.floor(rect.height * dpr);
      this.ctx.setTransform(dpr, 0, 0, dpr, 0, 0);
      this.w = rect.width;
      this.h = rect.height;
    }

    _loop(t) {
      this.t = t * 0.001;
      if (!this.w || !this.h) this._resize();
      if (this.w && this.h) {
        this.ctx.clearRect(0, 0, this.w, this.h);
        switch (this.type) {
          case 'curve':     this._curve();     break;
          case 'gr':        this._gr();        break;
          case 'sibilance': this._sibilance(); break;
          case 'wave':      this._wave();      break;
          case 'pitchtrack': this._pitchTrack(); break;
          case 'formant':   this._formant();   break;
          case 'bitcrush':  this._bitcrush();  break;
        }
      }
      requestAnimationFrame(this._loop);
    }

    setIntensity(v) { this.intensity = v; }

    _curve() {
      const { ctx, w, h } = this;
      const amount = 0.3 + this.intensity * 0.7;
      ctx.beginPath();
      for (let x = 0; x <= w; x++) {
        const nx = x / w;
        const bump = Math.exp(-Math.pow((nx - 0.55) / 0.16, 2)) * 0.7 * amount
                   + Math.exp(-Math.pow((nx - 0.22) / 0.11, 2)) * 0.3 * amount;
        const y = h - 4 - bump * (h - 8);
        x === 0 ? ctx.moveTo(x, y) : ctx.lineTo(x, y);
      }
      ctx.strokeStyle = this.accent;
      ctx.lineWidth = 1.5;
      ctx.lineJoin = 'round';
      ctx.shadowColor = this.accent;
      ctx.shadowBlur = 6;
      ctx.stroke();
      ctx.shadowBlur = 0;
      ctx.lineTo(w, h); ctx.lineTo(0, h); ctx.closePath();
      const g = ctx.createLinearGradient(0, 0, 0, h);
      g.addColorStop(0, 'rgba(46,139,255,.25)');
      g.addColorStop(1, 'rgba(46,139,255,0)');
      ctx.fillStyle = g;
      ctx.fill();
    }

    _gr() {
      const { ctx, w, h } = this;
      const base = 0.35 * this.intensity + 0.15 * Math.sin(this.t * 2.1);
      const gr = Math.max(0.05, Math.min(0.95, base));
      const barW = w - 8;
      const x = 4, y = h / 2 - 2;
      ctx.fillStyle = 'rgba(255,255,255,.05)';
      ctx.fillRect(x, y, barW, 4);
      const g = ctx.createLinearGradient(x, 0, x + barW, 0);
      g.addColorStop(0, '#2E8BFF');
      g.addColorStop(1, '#5AA3FF');
      ctx.fillStyle = g;
      ctx.shadowColor = 'rgba(46,139,255,.6)';
      ctx.shadowBlur = 6;
      ctx.fillRect(x + barW * (1 - gr), y, barW * gr, 4);
      ctx.shadowBlur = 0;
    }

    _sibilance() {
      const { ctx, w, h } = this;
      const bars = 32;
      const bw = w / bars;
      for (let i = 0; i < bars; i++) {
        const nx = i / bars;
        const isSib = nx > 0.65 && nx < 0.85;
        const amp = 0.25 + 0.45 * this.intensity * Math.sin(this.t * 2 + i * 0.5) * (isSib ? 1 : 0.4);
        const bh = Math.max(2, Math.abs(amp) * (h - 6));
        if (isSib) {
          ctx.fillStyle = '#5AA3FF';
          ctx.shadowColor = 'rgba(46,139,255,.6)';
          ctx.shadowBlur = 6;
        } else {
          ctx.fillStyle = 'rgba(90,163,255,.3)';
          ctx.shadowBlur = 0;
        }
        ctx.fillRect(i * bw + 1, h - bh - 2, Math.max(1, bw - 2), bh);
      }
      ctx.shadowBlur = 0;
    }

    _wave() {
      const { ctx, w, h } = this;
      const drive = 1 + this.intensity * 3;
      ctx.beginPath();
      const cy = h / 2;
      for (let x = 0; x <= w; x++) {
        const nx = x / w;
        const raw = Math.sin(nx * Math.PI * 4 + this.t * 2);
        const driven = Math.tanh(raw * drive) / Math.tanh(drive);
        const y = cy - driven * (h / 2 - 4);
        x === 0 ? ctx.moveTo(x, y) : ctx.lineTo(x, y);
      }
      ctx.strokeStyle = '#2E8BFF';
      ctx.lineWidth = 1.5;
      ctx.lineJoin = 'round';
      ctx.shadowColor = 'rgba(46,139,255,.6)';
      ctx.shadowBlur = 6;
      ctx.stroke();
      ctx.shadowBlur = 0;
    }

    _pitchTrack() {
      // Stepped pitch contour (Auto-Tune)
      const { ctx, w, h } = this;
      const steps = 8;
      const stepW = w / steps;
      ctx.strokeStyle = this.accent;
      ctx.lineWidth = 1.5;
      ctx.shadowColor = this.accent;
      ctx.shadowBlur = 6;
      ctx.lineJoin = 'round';
      ctx.beginPath();
      let started = false;
      for (let i = 0; i < steps; i++) {
        const nx = i / (steps - 1);
        const noteIndex = Math.floor((Math.sin(nx * Math.PI * 2 + this.t * 1.5) * 0.5 + 0.5) * 6);
        const y = h - 6 - (noteIndex / 6) * (h - 12);
        const x = i * stepW;
        if (!started) { ctx.moveTo(x, y); started = true; }
        else ctx.lineTo(x, y);
        ctx.lineTo(x + stepW, y);
      }
      ctx.stroke();
      ctx.shadowBlur = 0;
    }

    _formant() {
      // Formant bars
      const { ctx, w, h } = this;
      const centers = [0.25, 0.5, 0.75];
      const shift = (this.intensity - 0.5) * 0.15;
      centers.forEach((c, idx) => {
        const cx = c + shift;
        const amp = 0.5 + 0.3 * Math.sin(this.t * 1.8 + idx);
        const barW = 3;
        const bh = amp * (h - 8);
        const x = cx * w - barW / 2;
        const y = h - bh - 4;
        ctx.fillStyle = this.accent;
        ctx.shadowColor = this.accent;
        ctx.shadowBlur = 6;
        ctx.fillRect(x, y, barW, bh);
      });
      ctx.shadowBlur = 0;
    }

    _bitcrush() {
      // Stepped 8-bit style waveform
      const { ctx, w, h } = this;
      const levels = Math.max(4, Math.floor(24 * (1 - this.intensity * 0.8)));
      ctx.beginPath();
      const cy = h / 2;
      let prevX = 0, prevY = cy;
      for (let x = 0; x <= w; x += 2) {
        const nx = x / w;
        const raw = Math.sin(nx * Math.PI * 4 + this.t * 2);
        const quantized = Math.round(raw * levels) / levels;
        const y = cy - quantized * (h / 2 - 4);
        if (x === 0) { ctx.moveTo(x, y); }
        else {
          ctx.lineTo(prevX, y);
          ctx.lineTo(x, y);
        }
        prevX = x; prevY = y;
      }
      ctx.strokeStyle = this.accent;
      ctx.lineWidth = 1.5;
      ctx.lineJoin = 'round';
      ctx.shadowColor = this.accent;
      ctx.shadowBlur = 6;
      ctx.stroke();
      ctx.shadowBlur = 0;
    }

    destroy() { this._resizeObserver.disconnect(); }
  }

  /* ==========================================================
     CORE SYSTEMS (see js/*.js)
     ========================================================== */
  const VM = window.VM;
  const P = VM.params;
  const store = VM.store.createStore({ storage: safeStorage(), presets: VM.presets });

  function safeStorage() {
    try { const k = '__vm_probe__'; window.localStorage.setItem(k, '1'); window.localStorage.removeItem(k); return window.localStorage; }
    catch (e) { return null; } // private mode / file:// restrictions: run without persistence
  }

  /** Session-only data (not persisted): decoded audio + analysis results. */
  const session = {
    audio: { reference: null, target: null },
    features: { reference: null, target: null },
    names: { reference: null, target: null },
    isAnalyzing: false,
    lastMatch: null,
  };
  const ANALYSIS_KEY = 'vocalmatcher.v2.analysis'; // persisted summary of the last analysed files (no audio)

  /* ==========================================================
     MODULE SPECS (6 module cards) — values come from params.js
     ========================================================== */
  const MODULE_SPECS = [
    { id: 'eq', title: 'EQ', viz: 'curve', accent: '#2E8BFF' },
    { id: 'comp', title: 'Comp', viz: 'gr', accent: '#2E8BFF' },
    { id: 'deess', title: 'De-ess', viz: 'sibilance', accent: '#2E8BFF' },
    { id: 'sat', title: 'Sat', viz: 'wave', accent: '#2E8BFF' },
    { id: 'autotune', title: 'Auto-Tune', viz: 'pitchtrack', accent: '#22D3EE', keySelect: true },
    { id: 'shifter', title: 'Shifter', viz: 'bitcrush', accent: '#F472B6', bitToggle: true },
  ];
  /** Short option labels for the existing Scale select (labels must stay short: the select width is fixed). */
  const SCALE_LABELS = {
    major: 'Major', minor: 'Minor', chromatic: 'Chromatic', dorian: 'Dorian', phrygian: 'Phrygian',
    majorPentatonic: 'Maj Pent', minorPentatonic: 'Min Pent', blues: 'Blues', arabic: 'Arabic', custom: 'Custom',
  };

  const ui = { modules: {}, drawer: null, drawerModule: null, drawerKnobs: [], spectra: {}, presetMenu: null };

  function knobOpts(id) {
    const [min, max] = P.knobRange(id);
    const d = P.def(id);
    const dflt = typeof d.default === 'number' ? d.default : min;
    return { min, max, value: store.get(id), defaultValue: Math.max(min, Math.min(max, dflt)), unit: d.unit || '', format: (v) => P.format(id, v) };
  }
  /** Knob -> store. Continuous gestures become ONE undo step (begin/endGesture); wheel/keys coalesce. */
  function bindKnob(id, extra) {
    return Object.assign(knobOpts(id), {
      onStart: () => store.beginGesture(),
      onEnd: () => store.endGesture(),
      onChange: (v) => { store.set(id, v, { coalesce: true }); },
    }, extra || {});
  }

  /* ==========================================================
     MODULE CARD BUILDER (same markup as the original prototype)
     ========================================================== */
  function buildModuleCard(spec) {
    const card = document.createElement('div');
    card.className = 'module-card';
    card.dataset.module = spec.id;
    const cardParam = P.UI_MAP.card[spec.id];

    let keyHtml = '';
    if (spec.keySelect) {
      const keyOpts = VM.scales.KEYS.map((k) => `<option value="${k}">${k}</option>`).join('');
      const scaleOpts = P.def('autotune.scale').choices.map((s) => `<option value="${s}">${SCALE_LABELS[s] || s}</option>`).join('');
      keyHtml = `
        <div class="key-row">
          <label for="key-${spec.id}">Key</label>
          <select class="key-selector" id="key-${spec.id}" aria-label="Auto-Tune key">${keyOpts}</select>
        </div>
        <div class="scale-row">
          <label for="scale-${spec.id}">Scale</label>
          <select class="scale-selector" id="scale-${spec.id}" aria-label="Auto-Tune scale">${scaleOpts}</select>
        </div>
      `;
    }

    let bitHtml = '';
    if (spec.bitToggle) {
      bitHtml = `
        <div class="bit-toggle-row">
          <span class="bit-toggle-label">8-Bit Mode</span>
          <div class="bit-toggle" role="switch"
               aria-checked="false" aria-label="8-Bit mode" tabindex="0"></div>
        </div>
      `;
    }

    card.innerHTML = `
      <div class="module-header">
        <span class="module-title">${spec.title}</span>
        <div class="module-bypass" role="switch" aria-checked="true"
             tabindex="0" aria-label="Enable ${spec.title}"></div>
      </div>
      ${keyHtml}
      ${bitHtml}
      <div class="module-knob-wrap">
        <div class="vmknob" data-knob></div>
        <div class="module-value"></div>
      </div>
      <div class="module-viz"><canvas></canvas></div>
      <button class="module-expand" type="button" aria-label="Expand ${spec.title} settings" title="More settings">
        <svg width="10" height="10" viewBox="0 0 10 10" fill="none" aria-hidden="true">
          <path d="M2 3.5L5 6.5L8 3.5" stroke="currentColor" stroke-width="1.4" stroke-linecap="round" stroke-linejoin="round"/>
        </svg>
      </button>
    `;

    const knobEl = $('[data-knob]', card);
    const valueEl = $('.module-value', card);
    const [kmin, kmax] = P.knobRange(cardParam);

    function updateValueLabel(v) {
      const txt = P.format(cardParam, v);
      const m = txt.match(/([-+]?[\d.]+)\s*(.*)/);
      if (m) valueEl.innerHTML = `${m[1]}<span class="unit">${m[2] ? ' ' + m[2] : ''}</span>`;
      else valueEl.textContent = txt;
    }

    const viz = new ModuleViz($('canvas', card), spec.viz, spec.accent);
    const knob = new VMKnob(knobEl, bindKnob(cardParam));
    updateValueLabel(knob.getValue());
    viz.setIntensity((knob.getValue() - kmin) / (kmax - kmin));

    const bypass = $('.module-bypass', card);
    const onParam = P.UI_MAP.toggle[spec.id];
    const toggleBypass = () => store.set(onParam, !store.get(onParam));
    bypass.addEventListener('click', (e) => { e.stopPropagation(); toggleBypass(); });
    bypass.addEventListener('keydown', (e) => {
      if (e.key === 'Enter' || e.key === ' ') { e.preventDefault(); toggleBypass(); }
    });

    $('.module-expand', card).addEventListener('click', (e) => { e.stopPropagation(); openDrawer(spec); });

    let keySel = null, scaleSel = null;
    if (spec.keySelect) {
      keySel = $('.key-selector', card);
      scaleSel = $('.scale-selector', card);
      keySel.addEventListener('change', () => store.set(P.UI_MAP.key, keySel.value));
      scaleSel.addEventListener('change', () => store.set(P.UI_MAP.scale, scaleSel.value));
    }

    let bitToggle = null;
    if (spec.bitToggle) {
      bitToggle = $('.bit-toggle', card);
      const toggleBit = () => store.set(P.UI_MAP.bit, !store.get(P.UI_MAP.bit));
      bitToggle.addEventListener('click', toggleBit);
      bitToggle.addEventListener('keydown', (e) => {
        if (e.key === 'Enter' || e.key === ' ') { e.preventDefault(); toggleBit(); }
      });
    }

    ui.modules[spec.id] = { card, knob, viz, cardParam, onParam, kmin, kmax, updateValueLabel, keySel, scaleSel, bitToggle, bypass };
    return card;
  }

  /** Render one module card from the store (no events fired back). */
  function syncModule(id) {
    const m = ui.modules[id];
    if (!m) return;
    const v = store.get(m.cardParam);
    if (Math.abs(m.knob.getValue() - v) > 1e-9) m.knob.setValue(v, true);
    m.updateValueLabel(v);
    m.viz.setIntensity((v - m.kmin) / (m.kmax - m.kmin));
    const on = !!store.get(m.onParam);
    m.card.classList.toggle('bypassed', !on);
    m.bypass.setAttribute('aria-checked', String(on));
    if (m.keySel) {
      m.keySel.value = store.get(P.UI_MAP.key);
      m.scaleSel.value = store.get(P.UI_MAP.scale);
    }
    if (m.bitToggle) {
      const bit = !!store.get(P.UI_MAP.bit);
      m.bitToggle.classList.toggle('is-on', bit);
      m.bitToggle.setAttribute('aria-checked', String(bit));
    }
  }

  /* ==========================================================
     MODULE DRAWER (same markup; knobs bound to the same params as the cards)
     ========================================================== */
  function fillDrawer(spec) {
    const body = $('.drawer-body', ui.drawer);
    body.innerHTML = '';
    ui.drawerKnobs = [];
    P.UI_MAP.drawer[spec.id].forEach((id) => {
      const wrap = document.createElement('div');
      wrap.className = 'drawer-knob';
      wrap.innerHTML = `
        <div class="vmknob" data-drawer-knob></div>
        <div class="drawer-knob-label">${P.def(id).label}</div>
        <div class="drawer-knob-value"></div>
      `;
      const valueEl = $('.drawer-knob-value', wrap);
      const knob = new VMKnob($('[data-drawer-knob]', wrap), bindKnob(id));
      valueEl.textContent = P.format(id, store.get(id));
      body.appendChild(wrap);
      ui.drawerKnobs.push({ id, knob, valueEl });
    });
  }
  function syncDrawer() {
    ui.drawerKnobs.forEach(({ id, knob, valueEl }) => {
      const v = store.get(id);
      const [lo, hi] = P.knobRange(id);
      const kv = Math.max(lo, Math.min(hi, v));
      if (Math.abs(knob.getValue() - kv) > 1e-9) knob.setValue(kv, true);
      valueEl.textContent = P.format(id, v);
    });
  }

  function openDrawer(spec) {
    if (ui.drawerModule === spec.id) { closeDrawer(); return; }
    closeDrawer();
    const drawer = document.createElement('div');
    drawer.className = 'module-drawer';
    drawer.innerHTML = `
      <div class="drawer-header">
        <span class="drawer-title">${spec.title} — Details</span>
        <button class="drawer-close" type="button" aria-label="Close">
          <svg width="12" height="12" viewBox="0 0 12 12" fill="none" aria-hidden="true">
            <path d="M3 3l6 6M9 3l-6 6" stroke="currentColor" stroke-width="1.5" stroke-linecap="round"/>
          </svg>
        </button>
      </div>
      <div class="drawer-body"></div>
    `;
    ui.drawer = drawer;
    ui.drawerModule = spec.id;
    fillDrawer(spec);
    $('#app').appendChild(drawer);
    requestAnimationFrame(() => drawer.classList.add('is-open'));
    $('.drawer-close', drawer).addEventListener('click', closeDrawer);
    ui.modules[spec.id].card.classList.add('expanded');
  }

  function closeDrawer() {
    if (!ui.drawer) return;
    const drawer = ui.drawer;
    drawer.classList.remove('is-open');
    if (ui.drawerModule && ui.modules[ui.drawerModule]) ui.modules[ui.drawerModule].card.classList.remove('expanded');
    setTimeout(() => drawer.remove(), 220);
    ui.drawer = null; ui.drawerModule = null; ui.drawerKnobs = [];
  }

  /* ==========================================================
     INTENSITY SLIDER (global.intensity, 0..100)
     ========================================================== */
  let renderIntensity = () => {};
  function initIntensitySlider() {
    const track = $('#intensityTrack');
    const fill = $('#intensityFill');
    const thumb = $('#intensityThumb');
    const valueEl = $('#intensityValue');
    const setV = (v01) => store.set(P.UI_MAP.intensity, Math.round(Math.max(0, Math.min(1, v01)) * 100), { undo: false, markDirty: false });
    const get01 = () => store.get(P.UI_MAP.intensity) / 100;

    renderIntensity = () => {
      const pct = Math.round(store.get(P.UI_MAP.intensity));
      fill.style.width = `${pct}%`;
      thumb.style.left = `${pct}%`;
      valueEl.textContent = `${pct}%`;
      track.setAttribute('aria-valuenow', String(pct));
    };

    const setFromEvent = (e) => {
      const rect = track.getBoundingClientRect();
      const clientX = e.touches ? e.touches[0].clientX : e.clientX;
      setV((clientX - rect.left) / rect.width);
    };
    const onDown = (e) => {
      e.preventDefault();
      thumb.classList.add('dragging');
      setFromEvent(e);
      const onMove = (ev) => setFromEvent(ev);
      const onUp = () => {
        thumb.classList.remove('dragging');
        window.removeEventListener('mousemove', onMove);
        window.removeEventListener('mouseup', onUp);
        window.removeEventListener('touchmove', onMove);
        window.removeEventListener('touchend', onUp);
      };
      window.addEventListener('mousemove', onMove);
      window.addEventListener('mouseup', onUp);
      window.addEventListener('touchmove', onMove, { passive: false });
      window.addEventListener('touchend', onUp);
    };
    track.addEventListener('mousedown', onDown);
    track.addEventListener('touchstart', onDown, { passive: false });
    track.addEventListener('keydown', (e) => {
      if (e.key === 'ArrowRight' || e.key === 'ArrowUp') { e.preventDefault(); setV(get01() + 0.02); }
      else if (e.key === 'ArrowLeft' || e.key === 'ArrowDown') { e.preventDefault(); setV(get01() - 0.02); }
      else if (e.key === 'Home') { e.preventDefault(); setV(0); }
      else if (e.key === 'End') { e.preventDefault(); setV(1); }
    });
    renderIntensity();
  }

  /* ==========================================================
     A/B TOGGLE (store slots A/B; C/D + named snapshots via API)
     ========================================================== */
  function renderAB() {
    const active = store.activeSlot.toLowerCase();
    $$('.ab-btn', $('#abToggle')).forEach((b) => {
      const isActive = b.dataset.ab === active;
      b.classList.toggle('is-active', isActive);
      b.setAttribute('aria-pressed', String(isActive));
    });
  }
  function initABToggle() {
    $$('.ab-btn', $('#abToggle')).forEach((btn) => {
      btn.addEventListener('click', () => {
        const target = btn.dataset.ab.toUpperCase();
        if (!store.switchSlot(target)) return;
        renderAB();
        $('#matchBar').animate(
          [{ filter: 'brightness(1)' }, { filter: 'brightness(1.15)' }, { filter: 'brightness(1)' }],
          { duration: 250, easing: 'ease-out' }
        );
        announce(`Slot ${target} recalled.`);
      });
    });
    renderAB();
  }

  /* ==========================================================
     STATS (real measurements only; "—" until a file is analysed)
     ========================================================== */
  function animateStat(el, from, to, opts = {}) {
    const dur = opts.duration || 600;
    const dec = opts.decimals ?? 1;
    const unit = opts.unit || '';
    const start = performance.now();
    const tick = (now) => {
      const t = Math.min(1, (now - start) / dur);
      const eased = 1 - Math.pow(1 - t, 3);
      const v = from + (to - from) * eased;
      el.textContent = `${v.toFixed(dec)}${unit}`;
      if (t < 1) requestAnimationFrame(tick);
    };
    requestAnimationFrame(tick);
  }
  function setStats(which, f) {
    const prefix = which === 'reference' ? 'ref' : 'target';
    const items = [['rms', f ? f.rmsDb : null, ' dB'], ['crest', f ? f.crestDb : null, ''], ['lufs', f ? f.lufs : null, '']];
    items.forEach(([k, v, unit]) => {
      const el = $(`[data-stat="${k}-${prefix}"]`);
      if (!el) return;
      if (v === null || !Number.isFinite(v)) { el.textContent = '—'; return; }
      const m = el.textContent.match(/-?[\d.]+/);
      animateStat(el, m ? parseFloat(m[0]) : v, v, { duration: 500, decimals: 1, unit });
    });
  }
  /** Measured display spectrum (dB per bar) -> 0..1 bar heights (60 dB range under the peak bar). */
  function spectrumTo01(displayDb) {
    const max = Math.max.apply(null, displayDb);
    return displayDb.map((d) => Math.max(0, Math.min(1, (d - (max - 60)) / 60)));
  }
  function setCardTitle(which) {
    const card = which === 'reference' ? $('#referenceCard') : $('#targetCard');
    const f = session.features[which];
    const name = session.names[which];
    const k = f && f.pitch && f.pitch.key && f.pitch.key.key ? `${f.pitch.key.key} ${f.pitch.key.scale} (estimate, ${Math.round(f.pitch.key.confidence * 100)}% confidence)` : 'key not estimated';
    card.title = f ? `${name} — ${f.duration.toFixed(1)} s, peak ${f.peakDb.toFixed(1)} dBFS, centroid ${Math.round(f.centroidHz)} Hz, sibilance ${f.sibilanceDb.toFixed(1)} dB, dynamics ${f.dynamicsDb.toFixed(1)} dB, ${k}` : '';
  }

  /* ==========================================================
     LOAD BUTTONS — real file decode + analysis
     ========================================================== */
  function initLoadButtons() {
    const input = document.createElement('input');
    input.type = 'file';
    input.accept = 'audio/*,.wav,.mp3,.flac,.ogg,.m4a,.aac';
    input.hidden = true;
    input.setAttribute('aria-hidden', 'true');
    input.tabIndex = -1;
    document.body.appendChild(input); // outside #app: no layout impact
    let pending = null;

    $$('[data-load]').forEach((btn) => {
      btn.addEventListener('click', () => {
        if (session.isAnalyzing) return;
        pending = btn.dataset.load;
        input.value = '';
        input.click();
      });
    });
    input.addEventListener('change', () => {
      const file = input.files && input.files[0];
      if (file && pending) loadFile(pending, file);
    });
  }

  async function loadFile(which, file) {
    const card = which === 'reference' ? $('#referenceCard') : $('#targetCard');
    const spec = ui.spectra[which];
    card.classList.add('analyzing');
    spec.setAnalyzing(true);
    try {
      const buf = await VM.analysis.decodeFile(file);
      await new Promise((r) => setTimeout(r, 0));
      const f = VM.analysis.analyze(buf);
      session.audio[which] = buf;
      session.features[which] = f;
      session.names[which] = file.name;
      spec.setRealData(spectrumTo01(f.displayDb));
      setStats(which, f);
      setCardTitle(which);
      persistAnalysis();
      card.classList.add('pulse-success');
      setTimeout(() => card.classList.remove('pulse-success'), 750);
      const key = f.pitch && f.pitch.key && f.pitch.key.key
        ? ` Estimated key ${f.pitch.key.key} ${f.pitch.key.scale}, confidence ${Math.round(f.pitch.key.confidence * 100)}%.` : '';
      announce(`${which === 'reference' ? 'Reference' : 'Target'} loaded: ${file.name}. LUFS ${f.lufs.toFixed(1)}, RMS ${f.rmsDb.toFixed(1)} dB, crest ${f.crestDb.toFixed(1)} dB.${key}`);
      return f;
    } catch (err) {
      announce(`Could not read ${file.name}: ${err && err.message ? err.message : err}`);
      console.warn('[VocalMatcher] decode/analysis failed:', err);
      return null;
    } finally {
      card.classList.remove('analyzing');
      spec.setAnalyzing(false);
    }
  }

  /** Persist a summary of analysed files (not the audio) so the cards survive a refresh. */
  function persistAnalysis() {
    const st = safeStorage();
    if (!st) return;
    const pick = (f, name) => (f ? { name, rmsDb: f.rmsDb, crestDb: f.crestDb, lufs: f.lufs, peakDb: f.peakDb, centroidHz: f.centroidHz,
      sibilanceDb: f.sibilanceDb, dynamicsDb: f.dynamicsDb, duration: f.duration, displayDb: f.displayDb,
      pitch: f.pitch ? { key: f.pitch.key } : null } : null);
    try {
      st.setItem(ANALYSIS_KEY, JSON.stringify({ v: 1, reference: pick(session.features.reference, session.names.reference), target: pick(session.features.target, session.names.target) }));
    } catch (e) { /* quota: ignore */ }
  }
  function restoreAnalysis() {
    const st = safeStorage();
    let data = null;
    try { data = st && JSON.parse(st.getItem(ANALYSIS_KEY) || 'null'); } catch (e) { data = null; }
    ['reference', 'target'].forEach((w) => {
      const f = data && data[w];
      if (f && Array.isArray(f.displayDb)) {
        // summary only: the audio itself must be re-loaded before Match can run
        session.features[w] = f; session.names[w] = f.name;
        ui.spectra[w].setRealData(spectrumTo01(f.displayDb));
        setStats(w, f);
        setCardTitle(w);
      } else setStats(w, null);
    });
  }

  /* ==========================================================
     MATCH FLOW — real closed-loop match (js/match.js)
     ========================================================== */
  function initMatchFlow() {
    const btn = $('#matchBtn');
    const btnText = $('#matchText');
    const progress = $('#matchProgress');
    const cards = [$('#referenceCard'), $('#targetCard')];

    btn.addEventListener('click', async () => {
      if (session.isAnalyzing) return;
      if (!session.audio.reference || !session.audio.target) {
        const missing = !session.audio.reference && !session.audio.target ? 'LOAD VOCALS' : !session.audio.reference ? 'LOAD REF' : 'LOAD TARGET';
        btnText.textContent = missing;
        announce('Load a reference vocal and your target vocal first (audio must be re-loaded after a page refresh).');
        setTimeout(() => { btnText.textContent = 'MATCH'; }, 1400);
        return;
      }
      session.isAnalyzing = true;
      btn.disabled = true;
      btn.classList.add('analyzing');
      btnText.textContent = 'MATCHING';
      progress.style.width = '0%';
      cards.forEach((c) => c.classList.add('analyzing'));
      Object.values(ui.spectra).forEach((s) => s.setAnalyzing(true));

      const prevParams = store.getAll();
      let res = null, error = null;
      try {
        res = await VM.match.runMatch(session.audio.reference, session.audio.target, prevParams, {
          locks: store.lockedIds(),
          intensity: store.get('global.intensity'),
          onProgress: (f) => { progress.style.width = `${Math.round(f * 100)}%`; },
        });
      } catch (e) { error = e; console.warn('[VocalMatcher] match failed:', e); }

      if (res) {
        const r = store.setMany(res.params, { respectLocks: true, source: 'match' });
        store.addMatch({
          ref: session.names.reference, target: session.names.target,
          before: res.before.score, after: res.after.score, parts: res.after.parts,
          intensity: res.info.intensity, keyApplied: res.keyApplied,
          keyEstimate: res.keyEstimate ? { key: res.keyEstimate.key, scale: res.keyEstimate.scale, confidence: res.keyEstimate.confidence } : null,
          prevParams, params: store.getAll(), skippedLocked: r.skippedLocked,
        });
        session.lastMatch = res;
      }
      progress.style.width = '100%';
      setTimeout(() => {
        btn.classList.remove('analyzing');
        btn.classList.add('complete');
        btnText.textContent = 'MATCH';
        cards.forEach((c) => {
          c.classList.remove('analyzing');
          c.classList.add('pulse-success');
          setTimeout(() => c.classList.remove('pulse-success'), 750);
        });
        Object.values(ui.spectra).forEach((s) => s.setAnalyzing(false));
        setTimeout(() => { btn.classList.remove('complete'); progress.style.width = '0%'; }, 850);
        session.isAnalyzing = false;
        btn.disabled = false;
        if (res) {
          const key = res.keyApplied ? ` Key set to ${res.keyEstimate.key} ${res.keyEstimate.scale} (estimate).`
            : res.keyEstimate && res.keyEstimate.key ? ` Key not changed (estimate ${res.keyEstimate.key} ${res.keyEstimate.scale}, confidence ${Math.round(res.keyEstimate.confidence * 100)}% — too low).` : '';
          btn.title = `Match Quality ${res.after.score}% (was ${res.before.score}%) — measured on your vocal rendered through the chain. Tonal ${res.after.parts.tonal}%, centroid ${res.after.parts.centroid}%, sibilance ${res.after.parts.sibilance}%, crest ${res.after.parts.crest}%, dynamics ${res.after.parts.dynamics}%, loudness ${res.after.parts.loudness}%. Pitch, formant and Auto-Tune are not rendered.`;
          announce(`Match complete. Match Quality ${res.after.score}% (before ${res.before.score}%).${key}`);
        } else {
          announce(`Match failed: ${error && error.message ? error.message : 'unknown error'}`);
        }
      }, 260);
    });
  }

  /* ==========================================================
     PRESET MENU (Factory / Underground / User)
     ========================================================== */
  function presetTag(p) {
    if (!p.params['autotune.on']) return p.params['shifter.on'] && p.params['shifter.pitch'] ? `${p.params['shifter.pitch'] > 0 ? '+' : ''}${p.params['shifter.pitch']} st` : 'No tune';
    return 'Any key';
  }
  function buildPresetMenu() {
    const menu = ui.presetMenu;
    menu.innerHTML = '';
    const groups = {};
    VM.presets.list().forEach((p) => { (groups[p.category] = groups[p.category] || []).push(p); });
    const user = store.userPresets;
    if (user.length) groups.User = user;
    const activeId = store.preset.id;
    Object.entries(groups).forEach(([cat, items]) => {
      const catEl = document.createElement('div');
      catEl.className = 'preset-category';
      catEl.textContent = cat;
      menu.appendChild(catEl);
      items.forEach((preset) => {
        const item = document.createElement('button');
        item.type = 'button';
        item.className = 'preset-menu-item';
        if (preset.id === activeId || (activeId && activeId.split(':')[0] === preset.id)) item.classList.add('is-active');
        item.setAttribute('role', 'option');
        item.title = [preset.identity, preset.description, preset.limitations ? 'Limitations: ' + preset.limitations : ''].filter(Boolean).join('\n');
        item.innerHTML = `
          <span class="preset-name">${escapeHtml(preset.name)}</span>
          <span class="preset-key">${presetTag(preset)}</span>
        `;
        item.addEventListener('click', () => {
          applyPreset(preset.id);
          menu.classList.remove('is-open');
          $('#presetBtn').setAttribute('aria-expanded', 'false');
        });
        menu.appendChild(item);
      });
    });
  }
  function initPresetMenu() {
    const btn = $('#presetBtn');
    const menu = document.createElement('div');
    menu.className = 'preset-menu';
    menu.setAttribute('role', 'listbox');
    ui.presetMenu = menu;
    buildPresetMenu();
    $('#app').appendChild(menu);
    btn.addEventListener('click', (e) => {
      e.stopPropagation();
      if (!menu.classList.contains('is-open')) buildPresetMenu();
      const open = menu.classList.toggle('is-open');
      btn.setAttribute('aria-expanded', String(open));
    });
    document.addEventListener('click', (e) => {
      if (!menu.contains(e.target) && e.target !== btn) {
        menu.classList.remove('is-open');
        btn.setAttribute('aria-expanded', 'false');
      }
    });
  }
  function escapeHtml(s) { return String(s).replace(/[&<>"']/g, (c) => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;' }[c])); }

  /* ==========================================================
     APPLY PRESET (id, v2 object or legacy v1 object). Locked params are kept.
     ========================================================== */
  function applyPreset(presetOrId, opts) {
    const p = presetOrId && presetOrId.modules ? VM.store.migrateLegacyPreset(presetOrId) : presetOrId;
    const res = store.loadPreset(p, opts);
    $('#app').animate(
      [{ filter: 'brightness(1)' }, { filter: 'brightness(1.08)' }, { filter: 'brightness(1)' }],
      { duration: 260, easing: 'ease-out' }
    );
    const locked = res.skippedLocked.length ? ` ${res.skippedLocked.length} locked parameter(s) kept.` : '';
    announce(`Preset loaded: ${store.preset.name}.${locked}`);
    return res;
  }

  /* ==========================================================
     RENDER FROM STORE
     ========================================================== */
  function syncAll() {
    MODULE_SPECS.forEach((s) => syncModule(s.id));
    syncDrawer();
    renderIntensity();
    renderAB();
    $('#presetLabel').textContent = store.preset.name + (store.preset.dirty ? ' *' : '');
  }
  let syncQueued = false;
  function queueSync() {
    if (syncQueued) return;
    syncQueued = true;
    requestAnimationFrame(() => { syncQueued = false; syncAll(); });
  }

  function announce(msg) {
    const live = $('#liveRegion');
    if (live) live.textContent = msg;
  }

  /* ==========================================================
     KEYBOARD: Esc closes drawer, Ctrl/Cmd+Z undo, Ctrl/Cmd+Shift+Z or Ctrl+Y redo
     ========================================================== */
  function initKeyboard() {
    document.addEventListener('keydown', (e) => {
      if (e.key === 'Escape') { closeDrawer(); return; }
      const tag = (e.target && e.target.tagName) || '';
      if (tag === 'INPUT' || tag === 'TEXTAREA' || tag === 'SELECT') return;
      const mod = e.metaKey || e.ctrlKey;
      if (!mod) return;
      const k = e.key.toLowerCase();
      if (k === 'z' && !e.shiftKey) { e.preventDefault(); if (store.undo()) announce('Undo'); }
      else if ((k === 'z' && e.shiftKey) || k === 'y') { e.preventDefault(); if (store.redo()) announce('Redo'); }
    });
  }

  /* ==========================================================
     INIT
     ========================================================== */
  function init() {
    const restored = store.loadFromStorage();
    if (!restored) {
      store.loadPreset('default-match');
      store.storeSlot('A');
      store.flush();
    }

    const row = $('#moduleRow');
    MODULE_SPECS.forEach((spec) => row.appendChild(buildModuleCard(spec)));

    ui.spectra.reference = new SpectrumRenderer($('[data-canvas="reference"]'), { color: '#2E8BFF', glow: 'rgba(46,139,255,.55)' });
    ui.spectra.target = new SpectrumRenderer($('[data-canvas="target"]'), { color: '#7C5CFF', glow: 'rgba(124,92,255,.55)' });
    ui.spectra.reference.burst();
    ui.spectra.target.burst();

    initIntensitySlider();
    initABToggle();
    initMatchFlow();
    initLoadButtons();
    initPresetMenu();
    initKeyboard();
    restoreAnalysis();

    store.subscribe((type) => {
      if (type === 'change' || type === 'activeSlot') queueSync();
      if (type === 'userPresets' || type === 'favorites') buildPresetMenu();
    });
    syncAll();

    window.addEventListener('pagehide', () => store.flush());
    window.addEventListener('beforeunload', () => store.flush());

    /* Public API for features without visible controls (locks, C/D + named snapshots, variants,
       favorites, user presets, copy/paste, bypass, history). See docs/STATE-ARCHITECTURE.md. */
    const api = {
      store, presets: VM.presets, params: P,
      applyPreset, loadFile, session,
      loadVariant: (id, variant) => applyPreset(VM.presets.get(id, variant)),
      undo: () => store.undo(), redo: () => store.redo(),
      lock: (id) => store.lock(id), unlock: (id) => store.unlock(id),
      snapshot: (slot) => store.storeSlot(slot), recall: (slot) => store.recallSlot(slot),
      bypass: (on) => store.setBypass(on),
    };
    VM.app = api;
    // Backward-compatible handle from the original prototype.
    window.__VOCAL_MATCHER__ = {
      store, spectra: ui.spectra,
      presets: VM.presets.list(),
      applyPreset,
      get AppState() { // read-only compatibility view
        return { intensity: store.get('global.intensity') / 100, activeAB: store.activeSlot.toLowerCase(), activePreset: store.preset.name, isAnalyzing: session.isAnalyzing };
      },
    };
  }

  if (document.readyState === 'loading') {
    document.addEventListener('DOMContentLoaded', init);
  } else {
    init();
  }
})();
