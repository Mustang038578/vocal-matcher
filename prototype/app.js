/* ============================================================
   VOCAL MATCHER v2 — Prototype Logic
   Auto-Tune key/scale + Pitch/Formant shifter + 8-bit mode
   ============================================================ */

(() => {
  'use strict';

  const $  = (sel, root = document) => root.querySelector(sel);
  const $$ = (sel, root = document) => Array.from(root.querySelectorAll(sel));

  /* ==========================================================
     SIMULATED AUDIO LAYER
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
     GLOBAL STATE
     ========================================================== */
  const AppState = {
    intensity: 0.60,
    activeAB: 'a',
    abSnapshots: { a: null, b: null },
    modules: {},
    drawerValues: {},
    isAnalyzing: false,
    analyzingTimer: null,
    activePreset: 'Default Match',
  };

  /* ==========================================================
     CONSTANTS
     ========================================================== */
  const KEYS = ['C','C#','D','D#','E','F','F#','G','G#','A','A#','B'];
  const SCALES = ['Major','Minor','Chromatic'];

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
      };

      this.el.addEventListener('mousedown', onDown);

      this.el.addEventListener('touchstart', (e) => {
        if (e.touches.length !== 1) return;
        e.preventDefault();
        this.dragging = true;
        this.el.classList.add('dragging');
        this._startY = e.touches[0].clientY;
        this._startValue = this.value;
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

    setValue(v) {
      this.value = Math.max(this.min, Math.min(this.max, v));
      this._render();
      this.onChange(this.value);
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
      this._render(t);
      requestAnimationFrame(this._loop);
    }

    _render(t) {
      if (!this.w || !this.h) this._resize();
      if (!this.w || !this.h) return;

      const ctx = this.ctx;
      ctx.clearRect(0, 0, this.w, this.h);

      const now = t * 0.001;

      if (Math.random() < 0.035) {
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
        const env = Math.sin((i / (this.bars - 1)) * Math.PI);
        const breathe = 0.5 + 0.5 * Math.sin(now * 1.1 + this.phase + i * 0.14);
        const h = (this.data[i] * 0.75 + 0.08) * env * (0.85 + 0.15 * breathe);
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
     MODULE SPECS (6 modules)
     ========================================================== */
  const MODULE_SPECS = [
    {
      id: 'eq', title: 'EQ', viz: 'curve', accent: '#2E8BFF',
      knob: { min: -12, max: 12, value: 2.4, defaultValue: 0, unit: 'dB',
              format: (v) => `${v >= 0 ? '+' : ''}${v.toFixed(1)} dB` },
      drawer: [
        { id: 'eqLow',  name: 'Low',  min: -12, max: 12, value: 1.2, unit: 'dB',
          format: (v) => `${v >= 0 ? '+' : ''}${v.toFixed(1)} dB` },
        { id: 'eqMid',  name: 'Mid',  min: -12, max: 12, value: 2.4, unit: 'dB',
          format: (v) => `${v >= 0 ? '+' : ''}${v.toFixed(1)} dB` },
        { id: 'eqHigh', name: 'High', min: -12, max: 12, value: 0.8, unit: 'dB',
          format: (v) => `${v >= 0 ? '+' : ''}${v.toFixed(1)} dB` },
      ],
    },
    {
      id: 'comp', title: 'Comp', viz: 'gr', accent: '#2E8BFF',
      knob: { min: 0, max: 10, value: 3.5, defaultValue: 0, unit: 'dB',
              format: (v) => `${v.toFixed(1)} dB` },
      drawer: [
        { id: 'compThreshold', name: 'Threshold', min: -40, max: 0, value: -18,
          unit: 'dB', format: (v) => `${v.toFixed(0)} dB` },
        { id: 'compRatio',     name: 'Ratio',     min: 1, max: 8, value: 3,
          unit: ':1', format: (v) => `${v.toFixed(1)}:1` },
        { id: 'compAttack',    name: 'Attack',    min: 0, max: 100, value: 15,
          unit: 'ms', format: (v) => `${v.toFixed(0)} ms` },
      ],
    },
    {
      id: 'deess', title: 'De-ess', viz: 'sibilance', accent: '#2E8BFF',
      knob: { min: 0, max: 100, value: 42, defaultValue: 0, unit: '%',
              format: (v) => `${Math.round(v)}%` },
      drawer: [
        { id: 'deessFreq',   name: 'Frequency', min: 4000, max: 12000, value: 7000,
          unit: 'Hz', format: (v) => `${(v / 1000).toFixed(1)} kHz` },
        { id: 'deessAmount', name: 'Amount',    min: 0, max: 100, value: 42,
          unit: '%', format: (v) => `${Math.round(v)}%` },
        { id: 'deessWidth',  name: 'Width',     min: 0.1, max: 2, value: 0.8,
          unit: 'oct', format: (v) => `${v.toFixed(1)} oct` },
      ],
    },
    {
      id: 'sat', title: 'Sat', viz: 'wave', accent: '#2E8BFF',
      knob: { min: 0, max: 100, value: 25, defaultValue: 0, unit: '%',
              format: (v) => `${Math.round(v)}%` },
      drawer: [
        { id: 'satDrive', name: 'Drive', min: 0, max: 100, value: 25,
          unit: '%', format: (v) => `${Math.round(v)}%` },
        { id: 'satMix',   name: 'Mix',   min: 0, max: 100, value: 60,
          unit: '%', format: (v) => `${Math.round(v)}%` },
        { id: 'satTone',  name: 'Tone',  min: -6, max: 6, value: 0,
          unit: 'dB', format: (v) => `${v >= 0 ? '+' : ''}${v.toFixed(1)} dB` },
      ],
    },
    {
      id: 'autotune', title: 'Auto-Tune', viz: 'pitchtrack', accent: '#22D3EE',
      knob: { min: 0, max: 100, value: 75, defaultValue: 50, unit: '%',
              format: (v) => `${Math.round(v)}%` },
      keySelect: true,
      defaultKey: 'C',
      defaultScale: 'Major',
      drawer: [
        { id: 'autoRetune',  name: 'Retune',   min: 0, max: 100, value: 75,
          unit: 'ms', format: (v) => `${Math.round(v)} ms` },
        { id: 'autoHuman',   name: 'Humanize', min: 0, max: 100, value: 25,
          unit: '%', format: (v) => `${Math.round(v)}%` },
        { id: 'autoVibrato', name: 'Vibrato',  min: 0, max: 100, value: 15,
          unit: '%', format: (v) => `${Math.round(v)}%` },
      ],
    },
    {
      id: 'shifter', title: 'Shifter', viz: 'bitcrush', accent: '#F472B6',
      knob: { min: -12, max: 12, value: 0, defaultValue: 0, unit: 'st',
              format: (v) => `${v >= 0 ? '+' : ''}${v.toFixed(1)} st` },
      bitToggle: true,
      defaultBit: false,
      drawer: [
        { id: 'shiftFormant', name: 'Formant', min: -12, max: 12, value: 0,
          unit: 'st', format: (v) => `${v >= 0 ? '+' : ''}${v.toFixed(1)} st` },
        { id: 'shiftBitDepth', name: 'Bit Depth', min: 4, max: 16, value: 8,
          unit: 'bit', format: (v) => `${Math.round(v)} bit` },
        { id: 'shiftSR',       name: 'SR Reduce', min: 1, max: 32, value: 4,
          unit: 'x', format: (v) => `${Math.round(v)}x` },
      ],
    },
  ];

  /* ==========================================================
     PRESETS — including 7 underground 8-bit presets
     ========================================================== */
  const PRESETS = [
    // Factory
    {
      category: 'Factory',
      name: 'Default Match',
      key: 'C', scale: 'Major',
      modules: {
        eq: { value: 2.4, bypassed: false },
        comp: { value: 3.5, bypassed: false },
        deess: { value: 42, bypassed: false },
        sat: { value: 25, bypassed: false },
        autotune: { value: 75, bypassed: true },
        shifter: { value: 0, bypassed: true },
      },
      drawers: {},
      bitMode: false,
    },
    {
      category: 'Factory',
      name: 'Bright Pop Vocal',
      key: 'G', scale: 'Major',
      modules: {
        eq: { value: 4.0, bypassed: false },
        comp: { value: 4.2, bypassed: false },
        deess: { value: 55, bypassed: false },
        sat: { value: 20, bypassed: false },
        autotune: { value: 90, bypassed: false },
        shifter: { value: 0, bypassed: true },
      },
      drawers: { eqHigh: 3.5, autoRetune: 95, autoHuman: 10 },
      bitMode: false,
    },
    {
      category: 'Factory',
      name: 'Warm Ballad',
      key: 'F', scale: 'Major',
      modules: {
        eq: { value: -1.5, bypassed: false },
        comp: { value: 2.8, bypassed: false },
        deess: { value: 35, bypassed: false },
        sat: { value: 30, bypassed: false },
        autotune: { value: 60, bypassed: false },
        shifter: { value: 0, bypassed: true },
      },
      drawers: { eqLow: 2.0, autoHuman: 40 },
      bitMode: false,
    },
    {
      category: 'Factory',
      name: 'Rap / Hip-Hop',
      key: 'D', scale: 'Minor',
      modules: {
        eq: { value: 1.8, bypassed: false },
        comp: { value: 5.5, bypassed: false },
        deess: { value: 50, bypassed: false },
        sat: { value: 35, bypassed: false },
        autotune: { value: 85, bypassed: false },
        shifter: { value: 0, bypassed: true },
      },
      drawers: { compThreshold: -22, autoRetune: 85 },
      bitMode: false,
    },
    {
      category: 'Factory',
      name: 'Broadcast Polish',
      key: 'C', scale: 'Major',
      modules: {
        eq: { value: 3.0, bypassed: false },
        comp: { value: 6.5, bypassed: false },
        deess: { value: 70, bypassed: false },
        sat: { value: 15, bypassed: false },
        autotune: { value: 50, bypassed: true },
        shifter: { value: 0, bypassed: true },
      },
      drawers: { compRatio: 4.5, compThreshold: -24 },
      bitMode: false,
    },
    {
      category: 'Factory',
      name: 'Lo-Fi Texture',
      key: 'A', scale: 'Minor',
      modules: {
        eq: { value: -2.0, bypassed: false },
        comp: { value: 3.0, bypassed: false },
        deess: { value: 20, bypassed: false },
        sat: { value: 65, bypassed: false },
        autotune: { value: 40, bypassed: false },
        shifter: { value: 0, bypassed: false },
      },
      drawers: { satDrive: 65, autoHuman: 60, shiftBitDepth: 8 },
      bitMode: true,
    },

    // Underground 8-bit presets
    {
      category: 'Underground 8-Bit',
      name: 'SL4YER Rage',
      key: 'F', scale: 'Minor',
      modules: {
        eq: { value: 2.0, bypassed: false },
        comp: { value: 6.0, bypassed: false },
        deess: { value: 30, bypassed: false },
        sat: { value: 80, bypassed: false },
        autotune: { value: 95, bypassed: false },
        shifter: { value: 2.0, bypassed: false },
      },
      drawers: {
        eqHigh: 2.5, compRatio: 5.0, compThreshold: -24,
        autoRetune: 95, autoHuman: 5,
        shiftBitDepth: 8, shiftSR: 8, shiftFormant: 1.0,
      },
      bitMode: true,
    },
    {
      category: 'Underground 8-Bit',
      name: 'Prettifun Plugg',
      key: 'C#', scale: 'Minor',
      modules: {
        eq: { value: 1.2, bypassed: false },
        comp: { value: 3.0, bypassed: false },
        deess: { value: 40, bypassed: false },
        sat: { value: 35, bypassed: false },
        autotune: { value: 70, bypassed: false },
        shifter: { value: 1.0, bypassed: false },
      },
      drawers: {
        eqLow: 1.5, eqHigh: 2.0, autoRetune: 70, autoHuman: 35,
        shiftFormant: 2.0, shiftBitDepth: 8, shiftSR: 4,
      },
      bitMode: true,
    },
    {
      category: 'Underground 8-Bit',
      name: 'Westwood Emo',
      key: 'B', scale: 'Minor',
      modules: {
        eq: { value: 1.5, bypassed: false },
        comp: { value: 4.0, bypassed: false },
        deess: { value: 45, bypassed: false },
        sat: { value: 40, bypassed: false },
        autotune: { value: 65, bypassed: false },
        shifter: { value: 3.0, bypassed: false },
      },
      drawers: {
        eqHigh: 3.0, autoRetune: 65, autoHuman: 30, autoVibrato: 25,
        shiftFormant: 3.0, shiftBitDepth: 8, shiftSR: 3,
      },
      bitMode: true,
    },
    {
      category: 'Underground 8-Bit',
      name: 'Chipmunk Lead',
      key: 'E', scale: 'Major',
      modules: {
        eq: { value: 2.5, bypassed: false },
        comp: { value: 5.0, bypassed: false },
        deess: { value: 55, bypassed: false },
        sat: { value: 60, bypassed: false },
        autotune: { value: 90, bypassed: false },
        shifter: { value: 7.0, bypassed: false },
      },
      drawers: {
        eqHigh: 4.0, autoRetune: 90, autoHuman: 5,
        shiftFormant: 7.0, shiftBitDepth: 8, shiftSR: 6,
      },
      bitMode: true,
    },
    {
      category: 'Underground 8-Bit',
      name: 'Drill Rage',
      key: 'D#', scale: 'Minor',
      modules: {
        eq: { value: 1.0, bypassed: false },
        comp: { value: 7.0, bypassed: false },
        deess: { value: 25, bypassed: false },
        sat: { value: 70, bypassed: false },
        autotune: { value: 95, bypassed: false },
        shifter: { value: 1.0, bypassed: false },
      },
      drawers: {
        eqLow: 3.0, compRatio: 6.0, compThreshold: -26, compAttack: 5,
        autoRetune: 95, autoHuman: 5,
        shiftBitDepth: 8, shiftSR: 10, shiftFormant: 0.0,
      },
      bitMode: true,
    },
    {
      category: 'Underground 8-Bit',
      name: 'Plugg Bells',
      key: 'A', scale: 'Minor',
      modules: {
        eq: { value: 2.2, bypassed: false },
        comp: { value: 3.5, bypassed: false },
        deess: { value: 35, bypassed: false },
        sat: { value: 30, bypassed: false },
        autotune: { value: 80, bypassed: false },
        shifter: { value: 5.0, bypassed: false },
      },
      drawers: {
        eqMid: 4.0, eqHigh: 3.5, autoRetune: 80, autoHuman: 20,
        shiftFormant: 2.0, shiftBitDepth: 8, shiftSR: 3,
      },
      bitMode: true,
    },
    {
      category: 'Underground 8-Bit',
      name: 'Gritty 808 Rage',
      key: 'G', scale: 'Minor',
      modules: {
        eq: { value: 0.5, bypassed: false },
        comp: { value: 8.0, bypassed: false },
        deess: { value: 20, bypassed: false },
        sat: { value: 90, bypassed: false },
        autotune: { value: 92, bypassed: false },
        shifter: { value: -1.0, bypassed: false },
      },
      drawers: {
        eqLow: 4.0, compRatio: 7.0, compThreshold: -28, compAttack: 3,
        autoRetune: 92, autoHuman: 3,
        shiftBitDepth: 6, shiftSR: 12, shiftFormant: -1.0,
      },
      bitMode: true,
    },
  ];

  /* ==========================================================
     MODULE CARD BUILDER
     ========================================================== */
  function buildModuleCard(spec) {
    const card = document.createElement('div');
    card.className = 'module-card';
    card.dataset.module = spec.id;

    let keyHtml = '';
    if (spec.keySelect) {
      const keyOpts = KEYS.map(k =>
        `<option value="${k}"${k === spec.defaultKey ? ' selected' : ''}>${k}</option>`
      ).join('');
      const scaleOpts = SCALES.map(s =>
        `<option value="${s}"${s === spec.defaultScale ? ' selected' : ''}>${s}</option>`
      ).join('');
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
          <div class="bit-toggle${spec.defaultBit ? ' is-on' : ''}" role="switch"
               aria-checked="${spec.defaultBit}" aria-label="8-Bit mode" tabindex="0"></div>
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

    function updateValueLabel(v) {
      const txt = spec.knob.format(v);
      const m = txt.match(/([-+]?[\d.]+)\s*(.*)/);
      if (m) {
        valueEl.innerHTML = `${m[1]}<span class="unit">${m[2] ? ' ' + m[2] : ''}</span>`;
      } else {
        valueEl.textContent = txt;
      }
    }

    const vizCanvas = $('canvas', card);
    const viz = new ModuleViz(vizCanvas, spec.viz, spec.accent);

    const knob = new VMKnob(knobEl, {
      ...spec.knob,
      onChange: (v) => {
        updateValueLabel(v);
        const range = spec.knob.max - spec.knob.min;
        viz.setIntensity((v - spec.knob.min) / range);
        if (AppState.modules[spec.id]) AppState.modules[spec.id].value = v;
      },
    });
    updateValueLabel(knob.getValue());
    viz.setIntensity((knob.getValue() - spec.knob.min) / (spec.knob.max - spec.knob.min));

    const bypass = $('.module-bypass', card);
    bypass.setAttribute('aria-checked', 'true');
    bypass.setAttribute('aria-label', `Enable ${spec.title}`);
    const toggleBypass = () => {
      const nowBypassed = card.classList.toggle('bypassed');
      bypass.setAttribute('aria-checked', String(!nowBypassed));
      if (AppState.modules[spec.id]) AppState.modules[spec.id].bypassed = nowBypassed;
    };
    bypass.addEventListener('click', (e) => { e.stopPropagation(); toggleBypass(); });
    bypass.addEventListener('keydown', (e) => {
      if (e.key === 'Enter' || e.key === ' ') { e.preventDefault(); toggleBypass(); }
    });

    const expandBtn = $('.module-expand', card);
    expandBtn.addEventListener('click', (e) => {
      e.stopPropagation();
      openDrawer(spec);
    });

    // Key + scale selectors
    let keySel = null, scaleSel = null;
    if (spec.keySelect) {
      keySel = $('.key-selector', card);
      scaleSel = $('.scale-selector', card);
      keySel.addEventListener('change', () => {
        if (AppState.modules[spec.id]) AppState.modules[spec.id].key = keySel.value;
      });
      scaleSel.addEventListener('change', () => {
        if (AppState.modules[spec.id]) AppState.modules[spec.id].scale = scaleSel.value;
      });
    }

    // 8-bit toggle
    let bitToggle = null;
    if (spec.bitToggle) {
      bitToggle = $('.bit-toggle', card);
      const toggleBit = () => {
        const on = bitToggle.classList.toggle('is-on');
        bitToggle.setAttribute('aria-checked', String(on));
        if (AppState.modules[spec.id]) AppState.modules[spec.id].bitMode = on;
      };
      bitToggle.addEventListener('click', toggleBit);
      bitToggle.addEventListener('keydown', (e) => {
        if (e.key === 'Enter' || e.key === ' ') { e.preventDefault(); toggleBit(); }
      });
    }

    AppState.modules[spec.id] = {
      value: knob.getValue(),
      bypassed: false,
      knob, viz, card, spec,
      key: spec.keySelect ? spec.defaultKey : null,
      scale: spec.keySelect ? spec.defaultScale : null,
      bitMode: spec.bitToggle ? spec.defaultBit : null,
      keySel, scaleSel, bitToggle,
    };

    return card;
  }

  /* ==========================================================
     MODULE DRAWER
     ========================================================== */
  let activeDrawer = null;
  let activeDrawerModuleId = null;

  function openDrawer(spec) {
    if (activeDrawerModuleId === spec.id) {
      closeDrawer();
      return;
    }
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

    const body = $('.drawer-body', drawer);
    spec.drawer.forEach((d) => {
      const persisted = AppState.drawerValues[d.id];
      const initialValue = typeof persisted === 'number' ? persisted : d.value;

      const wrap = document.createElement('div');
      wrap.className = 'drawer-knob';
      wrap.innerHTML = `
        <div class="vmknob" data-drawer-knob></div>
        <div class="drawer-knob-label">${d.name}</div>
        <div class="drawer-knob-value"></div>
      `;
      const knobEl = $('[data-drawer-knob]', wrap);
      const valueEl = $('.drawer-knob-value', wrap);
      const knob = new VMKnob(knobEl, {
        ...d,
        value: initialValue,
        onChange: (v) => {
          AppState.drawerValues[d.id] = v;
          valueEl.textContent = d.format(v);
        },
      });
      valueEl.textContent = d.format(knob.getValue());
      body.appendChild(wrap);
    });

    $('#app').appendChild(drawer);
    requestAnimationFrame(() => drawer.classList.add('is-open'));

    $('.drawer-close', drawer).addEventListener('click', closeDrawer);

    activeDrawer = drawer;
    activeDrawerModuleId = spec.id;
    const card = AppState.modules[spec.id].card;
    card.classList.add('expanded');
  }

  function closeDrawer() {
    if (!activeDrawer) return;
    const drawer = activeDrawer;
    drawer.classList.remove('is-open');
    if (activeDrawerModuleId && AppState.modules[activeDrawerModuleId]) {
      AppState.modules[activeDrawerModuleId].card.classList.remove('expanded');
    }
    setTimeout(() => drawer.remove(), 220);
    activeDrawer = null;
    activeDrawerModuleId = null;
  }

  /* ==========================================================
     INTENSITY SLIDER
     ========================================================== */
  function initIntensitySlider() {
    const track = $('#intensityTrack');
    const fill = $('#intensityFill');
    const thumb = $('#intensityThumb');
    const valueEl = $('#intensityValue');
    let value = AppState.intensity;

    const render = () => {
      const pct = Math.round(value * 100);
      fill.style.width = `${pct}%`;
      thumb.style.left = `${pct}%`;
      valueEl.textContent = `${pct}%`;
      track.setAttribute('aria-valuenow', String(pct));
      AppState.intensity = value;
    };

    const setFromEvent = (e) => {
      const rect = track.getBoundingClientRect();
      const clientX = e.touches ? e.touches[0].clientX : e.clientX;
      const x = clientX - rect.left;
      value = Math.max(0, Math.min(1, x / rect.width));
      render();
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
      if (e.key === 'ArrowRight' || e.key === 'ArrowUp') {
        e.preventDefault(); value = Math.min(1, value + 0.02); render();
      } else if (e.key === 'ArrowLeft' || e.key === 'ArrowDown') {
        e.preventDefault(); value = Math.max(0, value - 0.02); render();
      } else if (e.key === 'Home') {
        e.preventDefault(); value = 0; render();
      } else if (e.key === 'End') {
        e.preventDefault(); value = 1; render();
      }
    });

    render();
  }

  /* ==========================================================
     A/B TOGGLE
     ========================================================== */
  function initABToggle() {
    const toggle = $('#abToggle');
    const buttons = $$('.ab-btn', toggle);

    function snapshotCurrent() {
      const snap = {
        modules: {},
        drawers: { ...AppState.drawerValues },
        presetName: AppState.activePreset,
      };
      for (const [id, mod] of Object.entries(AppState.modules)) {
        snap.modules[id] = {
          value: mod.knob.getValue(),
          bypassed: mod.card.classList.contains('bypassed'),
          key: mod.key,
          scale: mod.scale,
          bitMode: mod.bitMode,
        };
      }
      return snap;
    }

    function applySnapshot(snap) {
      if (!snap) return;
      AppState.drawerValues = { ...snap.drawers };

      for (const [id, s] of Object.entries(snap.modules)) {
        const mod = AppState.modules[id];
        if (!mod) continue;
        mod.knob.setValue(s.value);
        const isBypassed = mod.card.classList.contains('bypassed');
        if (isBypassed !== s.bypassed) {
          mod.card.classList.toggle('bypassed', s.bypassed);
          $('.module-bypass', mod.card).setAttribute('aria-checked', String(!s.bypassed));
        }
        // Auto-tune key/scale
        if (mod.keySel && s.key) {
          mod.keySel.value = s.key;
          mod.key = s.key;
        }
        if (mod.scaleSel && s.scale) {
          mod.scaleSel.value = s.scale;
          mod.scale = s.scale;
        }
        // Shifter bit mode
        if (mod.bitToggle && typeof s.bitMode === 'boolean') {
          mod.bitToggle.classList.toggle('is-on', s.bitMode);
          mod.bitToggle.setAttribute('aria-checked', String(s.bitMode));
          mod.bitMode = s.bitMode;
        }
      }

      // Refresh open drawer
      if (activeDrawer && activeDrawerModuleId) {
        const spec = MODULE_SPECS.find((m) => m.id === activeDrawerModuleId);
        if (spec) {
          const body = $('.drawer-body', activeDrawer);
          if (body) {
            body.innerHTML = '';
            spec.drawer.forEach((d) => {
              const persisted = AppState.drawerValues[d.id];
              const initialValue = typeof persisted === 'number' ? persisted : d.value;
              const wrap = document.createElement('div');
              wrap.className = 'drawer-knob';
              wrap.innerHTML = `
                <div class="vmknob" data-drawer-knob></div>
                <div class="drawer-knob-label">${d.name}</div>
                <div class="drawer-knob-value"></div>
              `;
              const knobEl = $('[data-drawer-knob]', wrap);
              const valueEl = $('.drawer-knob-value', wrap);
              const knob = new VMKnob(knobEl, {
                ...d,
                value: initialValue,
                onChange: (v) => {
                  AppState.drawerValues[d.id] = v;
                  valueEl.textContent = d.format(v);
                },
              });
              valueEl.textContent = d.format(knob.getValue());
              body.appendChild(wrap);
            });
          }
        }
      }
    }

    AppState.abSnapshots.a = snapshotCurrent();
    AppState.abSnapshots.b = snapshotCurrent();

    buttons.forEach((btn) => {
      btn.addEventListener('click', () => {
        const target = btn.dataset.ab;
        if (target === AppState.activeAB) return;

        AppState.abSnapshots[AppState.activeAB] = snapshotCurrent();

        AppState.activeAB = target;
        buttons.forEach((b) => {
          const isActive = b.dataset.ab === target;
          b.classList.toggle('is-active', isActive);
          b.setAttribute('aria-pressed', String(isActive));
        });

        applySnapshot(AppState.abSnapshots[target]);

        const matchBar = $('#matchBar');
        matchBar.animate(
          [{ filter: 'brightness(1)' }, { filter: 'brightness(1.15)' }, { filter: 'brightness(1)' }],
          { duration: 250, easing: 'ease-out' }
        );
      });
    });
  }

  /* ==========================================================
     STAT COUNTER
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

  function refreshStats(seed) {
    const refStats = SimulatedAudio.generateStats(seed);
    const tgtStats = SimulatedAudio.generateStats(seed * 1.37 + 0.11);

    const updates = [
      { el: $('[data-stat="rms-ref"]'),    to: refStats.rms,   unit: ' dB', dec: 1 },
      { el: $('[data-stat="crest-ref"]'),  to: refStats.crest, unit: '',    dec: 1 },
      { el: $('[data-stat="lufs-ref"]'),   to: refStats.lufs,  unit: '',    dec: 1 },
      { el: $('[data-stat="rms-target"]'), to: tgtStats.rms,   unit: ' dB', dec: 1 },
      { el: $('[data-stat="crest-target"]'), to: tgtStats.crest, unit: '',  dec: 1 },
      { el: $('[data-stat="lufs-target"]'),  to: tgtStats.lufs,  unit: '',  dec: 1 },
    ];

    updates.forEach(({ el, to, unit, dec }) => {
      if (!el) return;
      const fromMatch = el.textContent.match(/-?[\d.]+/);
      const from = fromMatch ? parseFloat(fromMatch[0]) : to;
      animateStat(el, from, to, { duration: 500, decimals: dec, unit });
    });
  }

  /* ==========================================================
     MATCH FLOW
     ========================================================== */
  function initMatchFlow(spectra) {
    const btn = $('#matchBtn');
    const btnText = $('#matchText');
    const progress = $('#matchProgress');
    const refCard = $('#referenceCard');
    const tgtCard = $('#targetCard');
    const cards = [refCard, tgtCard];

    btn.addEventListener('click', () => {
      if (AppState.isAnalyzing) return;
      AppState.isAnalyzing = true;
      btn.disabled = true;

      btn.classList.add('analyzing');
      btnText.textContent = 'MATCHING';
      progress.style.width = '0%';
      cards.forEach((c) => c.classList.add('analyzing'));
      spectra.forEach((s) => s.setAnalyzing(true));

      let p = 0;
      const interval = setInterval(() => {
        p += Math.random() * 12 + 5;
        if (p >= 100) {
          p = 100;
          progress.style.width = '100%';
          clearInterval(interval);
          AppState.analyzingTimer = null;

          setTimeout(() => {
            btn.classList.remove('analyzing');
            btn.classList.add('complete');
            btnText.textContent = 'MATCH';
            cards.forEach((c) => {
              c.classList.remove('analyzing');
              c.classList.add('pulse-success');
              setTimeout(() => c.classList.remove('pulse-success'), 750);
            });
            spectra.forEach((s) => s.setAnalyzing(false));
            setTimeout(() => {
              btn.classList.remove('complete');
              progress.style.width = '0%';
            }, 850);

            refreshStats(Math.random());
            AppState.isAnalyzing = false;
            btn.disabled = false;

            const live = $('#liveRegion');
            if (live) live.textContent = 'Match complete. Parameters updated.';
          }, 260);
        } else {
          progress.style.width = `${p}%`;
        }
      }, 90);
      AppState.analyzingTimer = interval;
    });
  }

  /* ==========================================================
     LOAD BUTTONS
     ========================================================== */
  function initLoadButtons(spectraMap) {
    $$('[data-load]').forEach((btn) => {
      btn.addEventListener('click', () => {
        const which = btn.dataset.load;
        const card = which === 'reference' ? $('#referenceCard') : $('#targetCard');
        const spec = spectraMap[which];
        card.classList.add('analyzing');
        spec.setAnalyzing(true);

        setTimeout(() => {
          card.classList.remove('analyzing');
          card.classList.add('pulse-success');
          spec.setAnalyzing(false);
          spec.burst();
          setTimeout(() => card.classList.remove('pulse-success'), 750);

          const stats = SimulatedAudio.generateStats();
          const prefix = which === 'reference' ? 'ref' : 'target';
          animateStat($(`[data-stat="rms-${prefix}"]`),   parseFloat($(`[data-stat="rms-${prefix}"]`).textContent),   stats.rms,   { unit: ' dB' });
          animateStat($(`[data-stat="crest-${prefix}"]`), parseFloat($(`[data-stat="crest-${prefix}"]`).textContent), stats.crest, { unit: '' });
          animateStat($(`[data-stat="lufs-${prefix}"]`),  parseFloat($(`[data-stat="lufs-${prefix}"]`).textContent),  stats.lufs,  { unit: '' });
        }, 900);
      });
    });
  }

  /* ==========================================================
     PRESET MENU (with categories + full apply)
     ========================================================== */
  function initPresetMenu() {
    const btn = $('#presetBtn');
    const label = $('#presetLabel');

    const menu = document.createElement('div');
    menu.className = 'preset-menu';
    menu.setAttribute('role', 'listbox');

    // Group presets by category
    const categories = {};
    PRESETS.forEach((p) => {
      if (!categories[p.category]) categories[p.category] = [];
      categories[p.category].push(p);
    });

    const current = label.textContent.trim();

    Object.entries(categories).forEach(([cat, items]) => {
      const catEl = document.createElement('div');
      catEl.className = 'preset-category';
      catEl.textContent = cat;
      menu.appendChild(catEl);

      items.forEach((preset) => {
        const item = document.createElement('button');
        item.type = 'button';
        item.className = 'preset-menu-item';
        if (preset.name === current) item.classList.add('is-active');
        item.setAttribute('role', 'option');
        item.innerHTML = `
          <span class="preset-name">${preset.name}</span>
          <span class="preset-key">${preset.key} ${preset.scale}</span>
        `;
        item.addEventListener('click', () => {
          applyPreset(preset);
          label.textContent = preset.name;
          $$('.preset-menu-item', menu).forEach((i) => i.classList.remove('is-active'));
          item.classList.add('is-active');
          menu.classList.remove('is-open');
          btn.setAttribute('aria-expanded', 'false');
        });
        menu.appendChild(item);
      });
    });

    $('#app').appendChild(menu);

    btn.addEventListener('click', (e) => {
      e.stopPropagation();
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

  /* ==========================================================
     APPLY PRESET
     ========================================================== */
  function applyPreset(preset) {
    AppState.activePreset = preset.name;

    // Apply module values + bypasses
    Object.entries(preset.modules).forEach(([id, state]) => {
      const mod = AppState.modules[id];
      if (!mod) return;
      mod.knob.setValue(state.value);
      const isBypassed = mod.card.classList.contains('bypassed');
      if (isBypassed !== state.bypassed) {
        mod.card.classList.toggle('bypassed', state.bypassed);
        $('.module-bypass', mod.card).setAttribute('aria-checked', String(!state.bypassed));
      }
    });

    // Apply key/scale
    const auto = AppState.modules['autotune'];
    if (auto && auto.keySel && preset.key) {
      auto.keySel.value = preset.key;
      auto.key = preset.key;
    }
    if (auto && auto.scaleSel && preset.scale) {
      auto.scaleSel.value = preset.scale;
      auto.scale = preset.scale;
    }

    // Apply 8-bit toggle
    const shifter = AppState.modules['shifter'];
    if (shifter && shifter.bitToggle && typeof preset.bitMode === 'boolean') {
      shifter.bitToggle.classList.toggle('is-on', preset.bitMode);
      shifter.bitToggle.setAttribute('aria-checked', String(preset.bitMode));
      shifter.bitMode = preset.bitMode;
    }

    // Apply drawer values
    AppState.drawerValues = { ...preset.drawers };

    // Refresh drawer if open
    if (activeDrawer && activeDrawerModuleId) {
      const spec = MODULE_SPECS.find((m) => m.id === activeDrawerModuleId);
      if (spec) {
        const body = $('.drawer-body', activeDrawer);
        if (body) {
          body.innerHTML = '';
          spec.drawer.forEach((d) => {
            const persisted = AppState.drawerValues[d.id];
            const initialValue = typeof persisted === 'number' ? persisted : d.value;
            const wrap = document.createElement('div');
            wrap.className = 'drawer-knob';
            wrap.innerHTML = `
              <div class="vmknob" data-drawer-knob></div>
              <div class="drawer-knob-label">${d.name}</div>
              <div class="drawer-knob-value"></div>
            `;
            const knobEl = $('[data-drawer-knob]', wrap);
            const valueEl = $('.drawer-knob-value', wrap);
            const knob = new VMKnob(knobEl, {
              ...d,
              value: initialValue,
              onChange: (v) => {
                AppState.drawerValues[d.id] = v;
                valueEl.textContent = d.format(v);
              },
            });
            valueEl.textContent = d.format(knob.getValue());
            body.appendChild(wrap);
          });
        }
      }
    }

    // Visual flash
    const app = $('#app');
    app.animate(
      [{ filter: 'brightness(1)' }, { filter: 'brightness(1.08)' }, { filter: 'brightness(1)' }],
      { duration: 260, easing: 'ease-out' }
    );

    const live = $('#liveRegion');
    if (live) live.textContent = `Preset loaded: ${preset.name}`;
  }

  /* ==========================================================
     INIT
     ========================================================== */
  function init() {
    const row = $('#moduleRow');
    MODULE_SPECS.forEach((spec) => {
      row.appendChild(buildModuleCard(spec));
    });

    const refCanvas = $('[data-canvas="reference"]');
    const tgtCanvas = $('[data-canvas="target"]');
    const refSpectrum = new SpectrumRenderer(refCanvas, {
      color: '#2E8BFF',
      glow: 'rgba(46,139,255,.55)',
    });
    const tgtSpectrum = new SpectrumRenderer(tgtCanvas, {
      color: '#7C5CFF',
      glow: 'rgba(124,92,255,.55)',
    });

    refSpectrum.burst();
    tgtSpectrum.burst();

    initIntensitySlider();
    initABToggle();
    initMatchFlow([refSpectrum, tgtSpectrum]);
    initLoadButtons({ reference: refSpectrum, target: tgtSpectrum });
    initPresetMenu();

    document.addEventListener('keydown', (e) => {
      if (e.key === 'Escape') closeDrawer();
    });

    window.__VOCAL_MATCHER__ = {
      AppState,
      spectra: { reference: refSpectrum, target: tgtSpectrum },
      presets: PRESETS,
      applyPreset,
    };
  }

  if (document.readyState === 'loading') {
    document.addEventListener('DOMContentLoaded', init);
  } else {
    init();
  }
})();