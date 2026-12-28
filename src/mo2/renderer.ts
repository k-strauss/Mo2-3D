import { rgbToCss, tintColor } from './colors';
import { FOCAL_LENGTH } from './constants';
import type { Mo2Command, Mo2Object, Mo2SceneState, RGB } from './types';

function regularPolygon(
  px: number,
  py: number,
  w: number,
  h: number,
  sides: number,
  startAngle = -Math.PI / 2
): Array<[number, number]> {
  const pts: Array<[number, number]> = [];
  for (let i = 0; i < sides; i++) {
    const a = startAngle + (i * 2 * Math.PI) / sides;
    pts.push([px + w / 2 + Math.cos(a) * (w / 2), py + h / 2 + Math.sin(a) * (h / 2)]);
  }
  return pts;
}

function drawPolygon(
  ctx: CanvasRenderingContext2D,
  pts: Array<[number, number]>,
  fill: boolean,
  fillStyle: string,
  strokeWidth: number,
  strokeStyle: string
) {
  if (pts.length === 0) return;
  ctx.beginPath();
  ctx.moveTo(pts[0][0], pts[0][1]);
  for (let i = 1; i < pts.length; i++) ctx.lineTo(pts[i][0], pts[i][1]);
  ctx.closePath();
  if (fill) {
    ctx.fillStyle = fillStyle;
    ctx.fill();
  }
  if (strokeWidth > 0) {
    ctx.strokeStyle = strokeStyle;
    ctx.lineWidth = strokeWidth;
    ctx.stroke();
  }
}

function roundRectPath(
  ctx: CanvasRenderingContext2D,
  x: number,
  y: number,
  w: number,
  h: number,
  r: number
) {
  const rr = Math.max(0, Math.min(r, w / 2, h / 2));
  ctx.beginPath();
  ctx.moveTo(x + rr, y);
  ctx.lineTo(x + w - rr, y);
  ctx.quadraticCurveTo(x + w, y, x + w, y + rr);
  ctx.lineTo(x + w, y + h - rr);
  ctx.quadraticCurveTo(x + w, y + h, x + w - rr, y + h);
  ctx.lineTo(x + rr, y + h);
  ctx.quadraticCurveTo(x, y + h, x, y + h - rr);
  ctx.lineTo(x, y + rr);
  ctx.quadraticCurveTo(x, y, x + rr, y);
  ctx.closePath();
}

function drawPlane(ctx: CanvasRenderingContext2D, obj: Mo2Object) {
  const { fonction: fn, px, py, x: w, y: h, borderSize, fill, round } = obj;
  const fillCol = rgbToCss(obj.couleur);
  const strokeCol = rgbToCss(obj.border);

  ctx.save();
  if (obj.rotation !== 0) {
    ctx.translate(px + w / 2, py + h / 2);
    ctx.rotate((obj.rotation * Math.PI) / 180);
    ctx.translate(-(px + w / 2), -(py + h / 2));
  }

  if (obj.shadow) {
    ctx.shadowColor = 'rgba(0, 0, 0, 0.45)';
    ctx.shadowBlur = 6;
    ctx.shadowOffsetX = 5;
    ctx.shadowOffsetY = 5;
  }

  if (fn === 'square' || fn === 'rectangle') {
    roundRectPath(ctx, px, py, w, h, round);
    if (fill) {
      ctx.fillStyle = fillCol;
      ctx.fill();
    }
    if (borderSize > 0) {
      ctx.strokeStyle = strokeCol;
      ctx.lineWidth = borderSize;
      ctx.stroke();
    }
  } else if (fn === 'line') {
    if (borderSize > 0) {
      ctx.beginPath();
      ctx.moveTo(px, py + h / 2);
      ctx.lineTo(px + w, py + h / 2);
      ctx.strokeStyle = fillCol;
      ctx.lineWidth = borderSize;
      ctx.stroke();
    }
  } else if (fn === 'circle' || fn === 'oval') {
    ctx.beginPath();
    ctx.ellipse(px + w / 2, py + h / 2, w / 2, h / 2, 0, 0, Math.PI * 2);
    if (fill) {
      ctx.fillStyle = fillCol;
      ctx.fill();
    }
    if (borderSize > 0) {
      ctx.strokeStyle = strokeCol;
      ctx.lineWidth = borderSize;
      ctx.stroke();
    }
  } else if (fn === 'triangle') {
    drawPolygon(ctx, [[px + w / 2, py], [px + w, py + h], [px, py + h]], fill, fillCol, borderSize, strokeCol);
  } else if (fn === 'diamond') {
    drawPolygon(
      ctx,
      [[px + w / 2, py], [px + w, py + h / 2], [px + w / 2, py + h], [px, py + h / 2]],
      fill,
      fillCol,
      borderSize,
      strokeCol
    );
  } else if (fn === 'pentagon') {
    drawPolygon(ctx, regularPolygon(px, py, w, h, 5), fill, fillCol, borderSize, strokeCol);
  } else if (fn === 'hexagon') {
    drawPolygon(ctx, regularPolygon(px, py, w, h, 6, -Math.PI / 6), fill, fillCol, borderSize, strokeCol);
  } else if (fn === 'octagon') {
    drawPolygon(ctx, regularPolygon(px, py, w, h, 8, -Math.PI / 8), fill, fillCol, borderSize, strokeCol);
  } else if (fn === 'trapezoid') {
    const r = w * 0.22;
    drawPolygon(ctx, [[px + r, py], [px + w - r, py], [px + w, py + h], [px, py + h]], fill, fillCol, borderSize, strokeCol);
  } else if (fn === 'parallelogram') {
    const d = w * 0.22;
    drawPolygon(ctx, [[px + d, py], [px + w, py], [px + w - d, py + h], [px, py + h]], fill, fillCol, borderSize, strokeCol);
  } else if (fn === 'star') {
    const pts: Array<[number, number]> = [];
    for (let i = 0; i < 10; i++) {
      const a = -Math.PI / 2 + (i * Math.PI) / 5;
      const r = i % 2 === 0 ? 0.5 : 0.22;
      pts.push([px + w / 2 + Math.cos(a) * w * r, py + h / 2 + Math.sin(a) * h * r]);
    }
    drawPolygon(ctx, pts, fill, fillCol, borderSize, strokeCol);
  } else if (fn === 'heart') {
    const pts: Array<[number, number]> = [];
    for (let i = 0; i < 64; i++) {
      const t = (2 * Math.PI * i) / 64;
      const hx = 16 * Math.pow(Math.sin(t), 3);
      const hy = 13 * Math.cos(t) - 5 * Math.cos(2 * t) - 2 * Math.cos(3 * t) - Math.cos(4 * t);
      pts.push([px + w / 2 + (hx * w) / 34, py + h * 0.48 - (hy * h) / 34]);
    }
    drawPolygon(ctx, pts, fill, fillCol, borderSize, strokeCol);
  } else if (fn === 'cross') {
    const a = w * 0.33;
    const b = h * 0.33;
    drawPolygon(
      ctx,
      [
        [px + a, py], [px + w - a, py], [px + w - a, py + b], [px + w, py + b],
        [px + w, py + h - b], [px + w - a, py + h - b], [px + w - a, py + h],
        [px + a, py + h], [px + a, py + h - b], [px, py + h - b], [px, py + b], [px + a, py + b],
      ],
      fill,
      fillCol,
      borderSize,
      strokeCol
    );
  } else if (fn === 'arrow') {
    const t = h * 0.35;
    const p = w * 0.35;
    drawPolygon(
      ctx,
      [
        [px, py + h / 2 - t / 2], [px + w - p, py + h / 2 - t / 2], [px + w - p, py],
        [px + w, py + h / 2], [px + w - p, py + h], [px + w - p, py + h / 2 + t / 2],
        [px, py + h / 2 + t / 2],
      ],
      fill,
      fillCol,
      borderSize,
      strokeCol
    );
  }

  ctx.restore();
}

function perspectiveFactor(pz: number): number {
  return FOCAL_LENGTH / Math.max(40, FOCAL_LENGTH + pz);
}

function projectPoint(
  obj: Mo2Object,
  pt: [number, number, number],
  width: number,
  height: number
): [number, number, number] {
  let [lx, ly, lz] = pt;
  const rx = (obj.rotationX * Math.PI) / 180;
  const ry = (obj.rotationY * Math.PI) / 180;
  const rz = ((obj.rotationZ || obj.rotation) * Math.PI) / 180;

  const y1 = ly * Math.cos(rx) - lz * Math.sin(rx);
  const z1 = ly * Math.sin(rx) + lz * Math.cos(rx);
  const x2 = lx * Math.cos(ry) + z1 * Math.sin(ry);
  const z2 = -lx * Math.sin(ry) + z1 * Math.cos(ry);
  lx = x2 * Math.cos(rz) - y1 * Math.sin(rz);
  ly = x2 * Math.sin(rz) + y1 * Math.cos(rz);
  lz = z2;

  const f = perspectiveFactor(obj.pz + lz);
  const cx = width / 2;
  const cy = height / 2;
  const sx = cx + (obj.px - cx) * f + lx * f + lz * f * 0.42;
  const sy = cy + (obj.py - cy) * f + ly * f - lz * f * 0.24;
  return [sx, sy, lz];
}

function extrude2D(pts: Array<[number, number]>, depth: number): {
  verts: Array<[number, number, number]>;
  faces: Array<[number[], number]>;
} {
  const n = pts.length;
  const verts: Array<[number, number, number]> = [
    ...pts.map(([x, y]): [number, number, number] => [x, y, -depth / 2]),
    ...pts.map(([x, y]): [number, number, number] => [x, y, depth / 2]),
  ];
  const faces: Array<[number[], number]> = [
    [Array.from({ length: n }, (_, i) => i), 0.72],
    [Array.from({ length: n }, (_, i) => i + n), 1.12],
  ];
  for (let i = 0; i < n; i++) {
    const j = (i + 1) % n;
    faces.push([[i, j, j + n, i + n], i % 2 === 0 ? 0.96 : 0.82]);
  }
  return { verts, faces };
}

function tubeMesh(rx: number, ry: number, h: number, segs: number, cone: boolean) {
  const verts: Array<[number, number, number]> = [];
  const faces: Array<[number[], number]> = [];
  if (cone) {
    for (let i = 0; i < segs; i++) {
      const a = (2 * Math.PI * i) / segs;
      verts.push([Math.cos(a) * rx, h / 2, Math.sin(a) * ry]);
    }
    const apex = verts.length;
    verts.push([0, -h / 2, 0]);
    faces.push([Array.from({ length: segs }, (_, i) => i), 0.68]);
    for (let i = 0; i < segs; i++) {
      const j = (i + 1) % segs;
      faces.push([[i, j, apex], 0.82 + 0.2 * Math.abs(Math.cos((2 * Math.PI * i) / segs))]);
    }
    return { verts, faces };
  }
  for (const y of [-h / 2, h / 2]) {
    for (let i = 0; i < segs; i++) {
      const a = (2 * Math.PI * i) / segs;
      verts.push([Math.cos(a) * rx, y, Math.sin(a) * ry]);
    }
  }
  for (let i = 0; i < segs; i++) {
    const j = (i + 1) % segs;
    faces.push([[i, j, segs + j, segs + i], 0.72 + 0.25 * Math.abs(Math.cos((2 * Math.PI * i) / segs))]);
  }
  faces.push([Array.from({ length: segs }, (_, i) => i), 0.68]);
  faces.push([Array.from({ length: segs }, (_, i) => segs + i), 1.08]);
  return { verts, faces };
}

function drawSolid(
  ctx: CanvasRenderingContext2D,
  obj: Mo2Object,
  litColor: RGB,
  width: number,
  height: number
) {
  const { fonction: f, x: w, y: h, z: d, borderSize, wireframe } = obj;
  const hx = w / 2;
  const hy = h / 2;
  const hz = d / 2;

  if (f === 'sphere' || f === 'oval3d') {
    const [cx, cy] = projectPoint(obj, [0, 0, 0], width, height);
    const fac = perspectiveFactor(obj.pz);
    const rw = Math.max(2, hx * 2 * fac);
    const rh = Math.max(2, hy * 2 * fac);

    ctx.save();
    if (obj.shadow) {
      ctx.shadowColor = 'rgba(0,0,0,0.4)';
      ctx.shadowBlur = 8;
      ctx.shadowOffsetX = 5;
      ctx.shadowOffsetY = 5;
    }
    if (!wireframe) {
      if (obj.light) {
        const grad = ctx.createRadialGradient(
          cx - rw * 0.18,
          cy - rh * 0.18,
          Math.max(1, rw * 0.04),
          cx,
          cy,
          Math.max(rw, rh) * 0.58
        );
        grad.addColorStop(0, '#ffffff');
        grad.addColorStop(0.28, rgbToCss(tintColor(litColor, 1.1)));
        grad.addColorStop(1, rgbToCss(tintColor(litColor, 0.45)));
        ctx.fillStyle = grad;
      } else {
        ctx.fillStyle = rgbToCss(litColor);
      }
      ctx.beginPath();
      ctx.ellipse(cx, cy, rw / 2, rh / 2, 0, 0, Math.PI * 2);
      ctx.fill();
    }
    if (borderSize > 0 || wireframe) {
      ctx.strokeStyle = rgbToCss(obj.border);
      ctx.lineWidth = Math.max(1, borderSize);
      ctx.beginPath();
      ctx.ellipse(cx, cy, rw / 2, rh / 2, 0, 0, Math.PI * 2);
      ctx.stroke();
      if (wireframe) {
        ctx.beginPath();
        ctx.ellipse(cx, cy, rw / 4, rh / 2, 0, 0, Math.PI * 2);
        ctx.stroke();
        ctx.beginPath();
        ctx.ellipse(cx, cy, rw / 2, rh / 5, 0, 0, Math.PI * 2);
        ctx.stroke();
      }
    }
    ctx.restore();
    return;
  }

  let verts: Array<[number, number, number]> = [];
  let faces: Array<[number[], number]> = [];

  if (f === 'cube' || f === 'box' || f === 'platform') {
    verts = [
      [-hx, -hy, -hz], [hx, -hy, -hz], [hx, hy, -hz], [-hx, hy, -hz],
      [-hx, -hy, hz], [hx, -hy, hz], [hx, hy, hz], [-hx, hy, hz],
    ];
    faces = [
      [[0, 1, 2, 3], 0.72], [[4, 5, 6, 7], 1.12], [[0, 1, 5, 4], 0.95],
      [[1, 2, 6, 5], 0.68], [[2, 3, 7, 6], 0.62], [[3, 0, 4, 7], 0.82],
    ];
  } else if (f === 'pyramid') {
    verts = [[-hx, hy, -hz], [hx, hy, -hz], [hx, hy, hz], [-hx, hy, hz], [0, -hy, 0]];
    faces = [[[0, 1, 4], 0.72], [[1, 2, 4], 0.95], [[2, 3, 4], 0.65], [[3, 0, 4], 0.85], [[0, 1, 2, 3], 0.58]];
  } else if (f === 'prism') {
    const tri: Array<[number, number, number]> = [[-hx, hy, -hz], [hx, hy, -hz], [0, -hy, -hz]];
    verts = [...tri, ...tri.map(([x, y]): [number, number, number] => [x, y, hz])];
    faces = [[[0, 1, 2], 0.72], [[3, 5, 4], 1.08], [[0, 1, 4, 3], 0.9], [[1, 2, 5, 4], 0.72], [[2, 0, 3, 5], 0.62]];
  } else if (f === 'diamond3d') {
    verts = [[0, -hy, 0], [0, hy, 0], [-hx, 0, 0], [hx, 0, 0], [0, 0, -hz], [0, 0, hz]];
    faces = [
      [[0, 2, 4], 1.08], [[0, 4, 3], 0.88], [[0, 3, 5], 1.0], [[0, 5, 2], 0.72],
      [[1, 4, 2], 0.62], [[1, 3, 4], 0.78], [[1, 5, 3], 0.68], [[1, 2, 5], 0.82],
    ];
  } else if (f === 'cylinder' || f === 'cone') {
    ({ verts, faces } = tubeMesh(hx, hz, h, 18, f === 'cone'));
  } else if (f === 'star3d' || f === 'heart3d' || f === 'cross3d' || f === 'arrow3d') {
    let shape: Array<[number, number]> = [];
    if (f === 'star3d') {
      for (let i = 0; i < 10; i++) {
        const a = -Math.PI / 2 + (i * Math.PI) / 5;
        const r = i % 2 === 0 ? 0.5 : 0.22;
        shape.push([Math.cos(a) * w * r, Math.sin(a) * h * r]);
      }
    } else if (f === 'heart3d') {
      for (let i = 0; i < 40; i++) {
        const t = (2 * Math.PI * i) / 40;
        const px = (16 * Math.pow(Math.sin(t), 3) * w) / 34;
        const py = (-(13 * Math.cos(t) - 5 * Math.cos(2 * t) - 2 * Math.cos(3 * t) - Math.cos(4 * t)) * h) / 34;
        shape.push([px, py]);
      }
    } else if (f === 'cross3d') {
      const a = w * 0.33;
      const b = h * 0.33;
      shape = [[-a, -hy], [a, -hy], [a, -b], [hx, -b], [hx, b], [a, b], [a, hy], [-a, hy], [-a, b], [-hx, b], [-hx, -b], [-a, -b]];
    } else {
      const t = h * 0.35;
      const p = w * 0.35;
      shape = [[-hx, -t / 2], [hx - p, -t / 2], [hx - p, -hy], [hx, 0], [hx - p, hy], [hx - p, t / 2], [-hx, t / 2]];
    }
    ({ verts, faces } = extrude2D(shape, d));
  } else if (f === 'capsule') {
    const rings = 10;
    const segs = 14;
    for (let i = 0; i <= rings; i++) {
      const a = -Math.PI / 2 + (Math.PI * i) / rings;
      const cy = Math.sin(a) * hy;
      const rad = Math.max(0.05, Math.cos(a));
      for (let j = 0; j < segs; j++) {
        const th = (2 * Math.PI * j) / segs;
        verts.push([Math.cos(th) * hx * rad, cy, Math.sin(th) * hz * rad]);
      }
    }
    for (let i = 0; i < rings; i++) {
      for (let j = 0; j < segs; j++) {
        const j2 = (j + 1) % segs;
        const a = i * segs + j;
        const b = i * segs + j2;
        const c = (i + 1) * segs + j2;
        const dIdx = (i + 1) * segs + j;
        faces.push([[a, b, c, dIdx], 0.78 + 0.24 * Math.abs(Math.cos(a))]);
      }
    }
  } else if (f === 'torus') {
    const segs = 28;
    const rMain = Math.max(4, Math.min(hx, hy) * 0.7);
    const rTube = Math.max(3, hz * 0.45);
    const tubePts = 8;
    for (let i = 0; i < segs; i++) {
      const u = (2 * Math.PI * i) / segs;
      for (let j = 0; j < tubePts; j++) {
        const v = (2 * Math.PI * j) / tubePts;
        const rr = rMain + rTube * Math.cos(v);
        verts.push([rr * Math.cos(u), rr * Math.sin(u), rTube * Math.sin(v)]);
      }
    }
    for (let i = 0; i < segs; i++) {
      const i2 = (i + 1) % segs;
      for (let j = 0; j < tubePts; j++) {
        const j2 = (j + 1) % tubePts;
        const a = i * tubePts + j;
        const b = i2 * tubePts + j;
        const c = i2 * tubePts + j2;
        const dd = i * tubePts + j2;
        faces.push([[a, b, c, dd], 0.75 + 0.3 * Math.sin((j / tubePts) * Math.PI)]);
      }
    }
  }

  const projected = verts.map((v) => projectPoint(obj, v, width, height));
  const sortedFaces = [...faces].sort((fa, fb) => {
    const za = fa[0].reduce((sum, idx) => sum + projected[idx][2], 0) / fa[0].length;
    const zb = fb[0].reduce((sum, idx) => sum + projected[idx][2], 0) / fb[0].length;
    return za - zb;
  });

  const borderCss = rgbToCss(obj.border);
  for (const [indices, shade] of sortedFaces) {
    const pts = indices.map((idx) => [projected[idx][0], projected[idx][1]] as [number, number]);
    if (wireframe) {
      drawPolygon(ctx, pts, false, '', Math.max(1, borderSize), borderCss);
    } else {
      const factor = obj.light ? shade : 1;
      drawPolygon(ctx, pts, true, rgbToCss(tintColor(litColor, factor)), borderSize, borderCss);
    }
  }
}

export function renderScene(
  ctx: CanvasRenderingContext2D,
  scene: Mo2SceneState,
  showGridOverride?: boolean
): void {
  const { objects, commands, memory, state } = scene;
  const W = state.width;
  const H = state.height;

  let bgColor: RGB = [35, 38, 48];
  for (const cmd of commands) {
    if (cmd.fonction === 'window' && Array.isArray(cmd.couleur)) bgColor = cmd.couleur as RGB;
    if (cmd.fonction === 'background' && Array.isArray(cmd.couleur)) bgColor = cmd.couleur as RGB;
  }
  ctx.clearRect(0, 0, W, H);
  ctx.fillStyle = rgbToCss(bgColor);
  ctx.fillRect(0, 0, W, H);

  const gridCmd = commands.find((c) => c.fonction === 'grid');
  if (showGridOverride ?? (gridCmd && gridCmd.visible !== false)) {
    const size = Math.max(8, Number(gridCmd?.size ?? 50));
    const col = Array.isArray(gridCmd?.couleur) ? rgbToCss(gridCmd.couleur as RGB, 0.55) : 'rgba(148, 163, 184, 0.25)';
    ctx.strokeStyle = col;
    ctx.lineWidth = Math.max(1, Number(gridCmd?.borderSize ?? 1));
    ctx.beginPath();
    for (let x = 0; x <= W; x += size) {
      ctx.moveTo(x, 0);
      ctx.lineTo(x, H);
    }
    for (let y = 0; y <= H; y += size) {
      ctx.moveTo(0, y);
      ctx.lineTo(W, y);
    }
    ctx.stroke();
  }

  const lights = commands.filter((c) => c.fonction === 'light' && c.visible !== false);
  const ambient = commands.find((c) => c.fonction === 'ambient');

  const sortedObjs = [...objects].sort((a, b) => a.layer - b.layer);
  for (const obj of sortedObjs) {
    if (obj.famille === 'particule' || !obj.visible || obj.detruit || obj.opacity <= 0) continue;
    ctx.save();
    ctx.globalAlpha = Math.max(0, Math.min(1, obj.opacity / 100));
    if (obj.famille === 'plane') {
      drawPlane(ctx, obj);
    } else {
      let level = 0.55 + (ambient ? (Number(ambient.power ?? 50) / 100) * 0.35 : 0.25);
      for (const l of lights) {
        const dist = Math.hypot(obj.px - Number(l.px ?? 0), obj.py - Number(l.py ?? 0));
        const rad = Math.max(1, 100 + Number(l.power ?? 100) * 4);
        level += Math.max(0, 1 - dist / rad) * (Number(l.power ?? 100) / 100) * 0.45;
      }
      level = Math.max(0.25, Math.min(1.5, level));
      drawSolid(ctx, obj, tintColor(obj.couleur, level), W, H);
    }
    ctx.restore();
  }

  // Particles
  for (const emitter of objects) {
    if (emitter.famille !== 'particule' || !emitter.visible || emitter.detruit) continue;
    const startCol = emitter.couleur;
    const endCol = emitter.endColor ?? startCol;
    const startOp = Number(emitter.opacity ?? 100);
    const endOp = Number(emitter.endOpacity ?? 0);
    const endSz = Number(emitter.endSize ?? 1);
    for (const p of emitter.particles ?? []) {
      const t = Math.min(1, p.age / Math.max(1, p.life));
      const rgb: RGB = [
        Math.round(startCol[0] + (endCol[0] - startCol[0]) * t),
        Math.round(startCol[1] + (endCol[1] - startCol[1]) * t),
        Math.round(startCol[2] + (endCol[2] - startCol[2]) * t),
      ];
      const rad = Math.max(1, p.size + (endSz - p.size) * t);
      const alpha = Math.max(0, Math.min(1, (startOp + (endOp - startOp) * t) / 100));
      ctx.fillStyle = rgbToCss(rgb, alpha);
      ctx.beginPath();
      ctx.arc(p.px, p.py, rad, 0, Math.PI * 2);
      ctx.fill();
    }
  }

  // UI elements
  const uiCmds = commands
    .filter((c) => c.fonction === 'text' || c.fonction === 'button' || c.fonction === 'bar')
    .sort((a, b) => Number(a.layer ?? 10) - Number(b.layer ?? 10));

  for (const cmd of uiCmds) {
    if (cmd.visible === false) continue;
    ctx.save();
    ctx.globalAlpha = Math.max(0, Math.min(1, Number(cmd.opacity ?? 100) / 100));
    if (cmd.fonction === 'text') {
      const size = Math.max(10, Number(cmd.size ?? 20));
      const raw = String(cmd.content ?? '').replace(/_/g, ' ');
      const text = raw.replace(/\{([A-Za-z0-9_]+)\}/g, (_, k) =>
        k in memory ? String(memory[k]) : `{${k}}`
      );
      ctx.font = `600 ${size}px ui-sans-serif, system-ui, sans-serif`;
      ctx.textBaseline = 'top';
      if (cmd.shadow) {
        ctx.fillStyle = 'rgba(0,0,0,0.45)';
        ctx.fillText(text, Number(cmd.px ?? 0) + 2, Number(cmd.py ?? 0) + 2);
      }
      ctx.fillStyle = Array.isArray(cmd.couleur) ? rgbToCss(cmd.couleur as RGB) : '#ffffff';
      ctx.fillText(text, Number(cmd.px ?? 0), Number(cmd.py ?? 0));
    } else if (cmd.fonction === 'button') {
      const x = Number(cmd.px ?? 0);
      const y = Number(cmd.py ?? 0);
      const w = Number(cmd.x ?? 120);
      const h = Number(cmd.y ?? 40);
      roundRectPath(ctx, x, y, w, h, Number(cmd.round ?? 10));
      ctx.fillStyle = Array.isArray(cmd.couleur) ? rgbToCss(cmd.couleur as RGB) : '#ffffff';
      ctx.fill();
      if (Number(cmd.borderSize ?? 2) > 0) {
        ctx.strokeStyle = Array.isArray(cmd.bord) ? rgbToCss(cmd.bord as RGB) : '#000000';
        ctx.lineWidth = Number(cmd.borderSize ?? 2);
        ctx.stroke();
      }
      ctx.font = `600 ${Math.max(10, Number(cmd.size ?? 18))}px ui-sans-serif, system-ui, sans-serif`;
      ctx.fillStyle = '#0f172a';
      ctx.textAlign = 'center';
      ctx.textBaseline = 'middle';
      ctx.fillText(String(cmd.content ?? '').replace(/_/g, ' '), x + w / 2, y + h / 2);
    } else if (cmd.fonction === 'bar') {
      const x = Number(cmd.px ?? 0);
      const y = Number(cmd.py ?? 0);
      const w = Number(cmd.x ?? 180);
      const h = Number(cmd.y ?? 20);
      ctx.fillStyle = '#334155';
      ctx.fillRect(x, y, w, h);
      let val = Number(cmd.value ?? 0);
      if (typeof cmd.value === 'string' && cmd.value in memory) val = Number(memory[cmd.value]);
      const max = Math.max(1, Number(cmd.max ?? 100));
      const ratio = Math.max(0, Math.min(1, val / max));
      ctx.fillStyle = Array.isArray(cmd.couleur) ? rgbToCss(cmd.couleur as RGB) : '#ef4444';
      ctx.fillRect(x, y, w * ratio, h);
      if (Number(cmd.borderSize ?? 2) > 0) {
        ctx.strokeStyle = Array.isArray(cmd.bord) ? rgbToCss(cmd.bord as RGB) : '#000000';
        ctx.lineWidth = Number(cmd.borderSize ?? 2);
        ctx.strokeRect(x, y, w, h);
      }
    }
    ctx.restore();
  }

  if (state.fin) {
    ctx.save();
    ctx.fillStyle = 'rgba(15, 23, 42, 0.72)';
    ctx.fillRect(0, 0, W, H);
    ctx.font = '800 44px ui-sans-serif, system-ui, sans-serif';
    ctx.fillStyle = state.fin === 'win' ? '#facc15' : '#f87171';
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';
    ctx.fillText(state.fin === 'win' ? 'VICTOIRE !' : 'GAME OVER', W / 2, H / 2);
    ctx.restore();
  }
}
