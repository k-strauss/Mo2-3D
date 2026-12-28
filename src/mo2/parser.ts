import { parseColor } from './colors';
import {
  GAME_COMMANDS,
  KNOWN_PROPERTIES,
  LIGHT_COMMANDS,
  PARTICLE_COLORS,
  PARTICLE_SET,
  PLANE_SET,
  REQUIRED_GAME_PROPS,
  SCENE_COMMANDS,
  SHAPE_SET,
  SOLID_SET,
  UI_COMMANDS,
} from './constants';
import { ErreurMo2D } from './types';
import type {
  AstBranch,
  AstNode,
  BytecodeArtifact,
  BytecodeOp,
  Mo2Command,
  Mo2Object,
  Mo2Value,
  RGB,
} from './types';

let uidCounter = 1;
export function nextId(prefix = 'mo2'): string {
  return `${prefix}_${uidCounter++}`;
}

export function stripComments(source: string): string[] {
  const lines = source.split(/\r?\n/);
  const result: string[] = [];
  let inBlock = false;
  let openLine = 1;

  for (let idx = 0; idx < lines.length; idx++) {
    const lineNum = idx + 1;
    const line = lines[idx];
    let out = '';
    let i = 0;
    let inString = false;
    let escaped = false;

    while (i < line.length) {
      if (inBlock) {
        const end = line.indexOf('///', i);
        if (end < 0) {
          i = line.length;
          break;
        }
        inBlock = false;
        i = end + 3;
        continue;
      }
      const ch = line[i];
      if (inString) {
        out += ch;
        if (escaped) escaped = false;
        else if (ch === '\\') escaped = true;
        else if (ch === '"') inString = false;
        i++;
        continue;
      }
      if (ch === '"') {
        inString = true;
        out += ch;
        i++;
        continue;
      }
      if (line.startsWith('///', i)) {
        inBlock = true;
        openLine = lineNum;
        i += 3;
        continue;
      }
      if (line.startsWith('//', i)) {
        break;
      }
      out += ch;
      i++;
    }
    result.push(out);
  }

  if (inBlock) {
    throw new ErreurMo2D(
      openLine,
      'commentaire /// jamais fermé',
      'ajoute /// pour fermer le commentaire multilignes'
    );
  }
  return result;
}

export function splitProperties(text: string): string[] {
  const items: string[] = [];
  let start = 0;
  let depth = 0;
  let inString = false;
  let escaped = false;

  for (let i = 0; i < text.length; i++) {
    const ch = text[i];
    if (inString) {
      if (escaped) escaped = false;
      else if (ch === '\\') escaped = true;
      else if (ch === '"') inString = false;
      continue;
    }
    if (ch === '"') {
      inString = true;
      continue;
    }
    if (ch === '(') depth++;
    else if (ch === ')') {
      depth--;
      if (depth < 0) throw new Error('parentheses incorrectes');
    } else if (ch === ',' && depth === 0) {
      items.push(text.slice(start, i).trim());
      start = i + 1;
    }
  }
  if (depth !== 0) throw new Error('parentheses incorrectes');
  items.push(text.slice(start).trim());
  return items.filter((s) => s.length > 0);
}

export function parsePropertyValue(raw: string): Mo2Value {
  const t = raw.trim();
  if (t === 'true' || t === 'false') return t === 'true';
  if (/^-?\d+$/.test(t)) return parseInt(t, 10);
  if (/^-?(?:\d+\.\d*|\d*\.\d+)$/.test(t)) return parseFloat(t);
  return t;
}

function unquoteIfString(val: Mo2Value): string {
  if (typeof val === 'string' && val.length >= 2 && val.startsWith('"') && val.endsWith('"')) {
    return val.slice(1, -1).replace(/\\"/g, '"').replace(/\\\\/g, '\\');
  }
  return String(val);
}

function parseControlHeader(text: string, lineNum: number): Record<string, string> {
  const colonIdx = text.indexOf(':');
  if (colonIdx < 0) {
    throw new ErreurMo2D(lineNum, "il manque ':' dans le contrôle", 'écris par exemple if : $score>=10 {');
  }
  const kind = text.slice(0, colonIdx).trim();
  const rest = text.slice(colonIdx + 1).trim();

  if (kind === 'if' || kind === 'while') {
    if (!rest) {
      throw new ErreurMo2D(lineNum, 'condition manquante', "écris directement une condition après ':'");
    }
    if (rest.startsWith('condition=')) {
      throw new ErreurMo2D(
        lineNum,
        'ne mets plus condition= dans un contrôle',
        "écris directement l'expression, par exemple if : $score>=10 {"
      );
    }
    return { condition: rest };
  }

  const proc: Record<string, string> = {};
  let parts: string[];
  try {
    parts = splitProperties(rest);
  } catch (err) {
    throw new ErreurMo2D(lineNum, err instanceof Error ? err.message : String(err), 'vérifie les parenthèses et les virgules');
  }
  for (const part of parts) {
    const eqIdx = part.indexOf('=');
    if (eqIdx < 0) {
      throw new ErreurMo2D(lineNum, `procédé invalide : ${part}`, 'utilise nom=valeur');
    }
    const key = part.slice(0, eqIdx).trim();
    const val = part.slice(eqIdx + 1).trim();
    if (key in proc) {
      throw new ErreurMo2D(lineNum, `procédé répété : ${key}`, 'supprime le doublon');
    }
    proc[key] = val;
  }
  return proc;
}

export function parseStructure(source: string): AstNode[] {
  const cleaned = stripComments(source);
  const lines: Array<[number, string]> = [];

  for (let i = 0; i < cleaned.length; i++) {
    const lineNum = i + 1;
    const text = cleaned[i].trim();
    if (text.startsWith('}') && text !== '}') {
      const rest = text.slice(1).trim();
      lines.push([lineNum, '}']);
      if (rest) lines.push([lineNum, rest]);
    } else {
      lines.push([lineNum, text]);
    }
  }

  function parseBlock(startIndex: number, expectClose: boolean): [AstNode[], number] {
    const nodes: AstNode[] = [];
    let index = startIndex;

    while (index < lines.length) {
      const [lineNum, text] = lines[index];
      if (!text || text.startsWith('#')) {
        index++;
        continue;
      }
      if (text === '}') {
        if (!expectClose) {
          throw new ErreurMo2D(lineNum, 'accolade } sans bloc ouvert', 'supprime cette accolade ou ouvre un bloc');
        }
        return [nodes, index + 1];
      }
      if (text.startsWith('else')) {
        throw new ErreurMo2D(
          lineNum,
          'else sans if correspondant',
          'place else ou else if juste après le bloc if'
        );
      }

      const defMatch = /^!([A-Za-z_][A-Za-z0-9_]*)\s*:\s*\{\s*$/.exec(text);
      if (defMatch) {
        const [body, nextIdx] = parseBlock(index + 1, true);
        nodes.push({ type: 'function_def', nom: defMatch[1], corps: body, ligne: lineNum });
        index = nextIdx;
        continue;
      }
      if (/^[A-Za-z_][A-Za-z0-9_]*\s*:\s*\{\s*$/.test(text)) {
        throw new ErreurMo2D(
          lineNum,
          "pour créer une fonction d'appel, ajoute ! devant le nom : !nom : { ... }",
          "utilise !nom : { ... } pour créer une fonction d'appel"
        );
      }
      if (/^![A-Za-z_][A-Za-z0-9_]*\s*;$/.test(text)) {
        throw new ErreurMo2D(
          lineNum,
          "le ! sert à créer une fonction d'appel. Pour appeler, écris nom; sans !",
          'écris nom; pour appeler une fonction déjà créée'
        );
      }
      if (/^![A-Za-z_][A-Za-z0-9_]*\s*:/.test(text)) {
        throw new ErreurMo2D(
          lineNum,
          "pas de procédés après le nom d'une fonction d'appel. Écris !nom : { ... }",
          "utilise des variables pour régler la fonction avant l'appel"
        );
      }

      const returnMatch = /^return(?:\s+(.+?))?\s*;$/.exec(text);
      if (returnMatch) {
        nodes.push({ type: 'return', expression: returnMatch[1] ?? null, ligne: lineNum });
        index++;
        continue;
      }

      if (text === 'break;' || text === 'continue;') {
        nodes.push({ type: text.slice(0, -1) as 'break' | 'continue', ligne: lineNum });
        index++;
        continue;
      }

      const callMatch = /^([A-Za-z_][A-Za-z0-9_]*)\s*;$/.exec(text);
      if (callMatch) {
        nodes.push({ type: 'call', nom: callMatch[1], ligne: lineNum });
        index++;
        continue;
      }

      const headerMatch = /^(if|while|for|repeat|every)\s*:\s*(.*?)\s*\{\s*$/.exec(text);
      if (headerMatch) {
        const blockType = headerMatch[1] as 'if' | 'while' | 'for' | 'repeat' | 'every';
        const rest = headerMatch[2];
        const props = parseControlHeader(`${blockType} : ${rest}`, lineNum);
        const [body, nextIdx] = parseBlock(index + 1, true);

        if (blockType === 'if') {
          const branches: AstBranch[] = [{ condition: props.condition ?? null, corps: body, ligne: lineNum }];
          index = nextIdx;
          while (index < lines.length && lines[index][1].startsWith('else')) {
            const [elseLine, elseText] = lines[index];
            const elseIfMatch = /^else\s+if\s*:\s*(.*?)\s*\{\s*$/.exec(elseText);
            const elseMatch = /^else\s*\{\s*$/.exec(elseText);
            if (elseIfMatch) {
              const elseProps = parseControlHeader(`if : ${elseIfMatch[1]}`, elseLine);
              const [elseBody, afterElse] = parseBlock(index + 1, true);
              branches.push({ condition: elseProps.condition ?? null, corps: elseBody, ligne: elseLine });
              index = afterElse;
            } else if (elseMatch) {
              const [elseBody, afterElse] = parseBlock(index + 1, true);
              branches.push({ condition: null, corps: elseBody, ligne: elseLine });
              index = afterElse;
              break;
            } else {
              throw new ErreurMo2D(
                elseLine,
                'syntaxe else incorrecte',
                'utilise } else if : condition { ou } else {'
              );
            }
          }
          nodes.push({ type: 'if', branches, ligne: lineNum });
          continue;
        }

        nodes.push({ type: blockType, procedes: props, corps: body, ligne: lineNum });
        index = nextIdx;
        continue;
      }

      if (text.includes('{') || text.includes('}')) {
        throw new ErreurMo2D(lineNum, 'accolade incorrecte', 'ouvre un bloc avec { et ferme-le avec }');
      }

      if (/^show\s*\(.*\)\s*;?$/.test(text)) {
        nodes.push({ type: 'show', texte: text, ligne: lineNum });
        index++;
        continue;
      }

      if (text === 'break' || text === 'continue') {
        nodes.push({ type: text, ligne: lineNum });
        index++;
        continue;
      }

      if (!text.endsWith(';')) {
        throw new ErreurMo2D(lineNum, 'point-virgule manquant', "termine l'instruction par ;");
      }

      nodes.push({ type: 'instruction', texte: text, ligne: lineNum });
      index++;
    }

    if (expectClose) {
      const lastLine = lines.length > 0 ? lines[lines.length - 1][0] : 1;
      throw new ErreurMo2D(lastLine, 'accolade } manquante', 'ferme le bloc avec }');
    }
    return [nodes, index];
  }

  const [tree] = parseBlock(0, false);
  return tree;
}

export type ParsedLineResult =
  | { kind: 'object'; object: Mo2Object }
  | { kind: 'command'; command: Mo2Command }
  | { kind: 'list'; fonction: 'add' | 'remove'; target: string; value: Mo2Value }
  | { kind: 'particle_action'; target: string; action: 'hide' | 'show' | 'destroy' | 'restart' };

export function parseLineInstruction(line: string, lineNum: number): ParsedLineResult | null {
  const text = line.trim();
  if (!text || text.startsWith('#')) return null;
  if (!text.endsWith(';')) {
    throw new Error("la ligne doit se terminer par ';'");
  }
  const instruction = text.slice(0, -1).trim();
  const colonIdx = instruction.indexOf(':');
  if (colonIdx < 0) {
    throw new Error("il manque ':' apres le nom de fonction");
  }
  const fnName = instruction.slice(0, colonIdx).trim();
  const rest = instruction.slice(colonIdx + 1).trim();

  const props: Record<string, Mo2Value> = {};
  for (const part of splitProperties(rest)) {
    const eqIdx = part.indexOf('=');
    if (eqIdx < 0) throw new Error(`procede invalide : ${part}`);
    const key = part.slice(0, eqIdx).trim();
    const rawVal = part.slice(eqIdx + 1).trim();
    if (key in props) throw new Error(`procede repete : ${key}`);
    if (!KNOWN_PROPERTIES.has(key)) throw new Error(`procédé inconnu : ${key}`);
    props[key] = parsePropertyValue(rawVal);
  }

  // Family 3: Particles
  if (PARTICLE_SET.has(fnName)) {
    const defaults: Record<string, Mo2Value> = {
      px: 0,
      py: 0,
      pz: 0,
      count: 24,
      color: PARTICLE_COLORS[fnName],
      size: 5,
      speed: 2,
      direction: 'up',
      life: 60,
      opacity: 100,
      gravity: 0.05,
      spread: 30,
      visible: true,
      layer: 5,
      loop: fnName !== 'explosion',
      endSize: 1,
      endOpacity: 0,
      rotation: 0,
    };
    const allowed = new Set([...Object.keys(defaults), 'name', 'endColor', 'attach', 'rotation']);
    for (const k of Object.keys(props)) {
      if (!allowed.has(k)) throw new Error(`le procédé ${k} n'est pas possible dans cette famille`);
    }
    const baseColor = parseColor(PARTICLE_COLORS[fnName]);
    const colorRaw = props.color;
    const endColorRaw = props.endColor;
    const couleur =
      colorRaw !== undefined && !String(colorRaw).includes('$') ? parseColor(String(colorRaw)) : baseColor;
    const endColor =
      endColorRaw !== undefined && !String(endColorRaw).includes('$') ? parseColor(String(endColorRaw)) : couleur;

    const numVal = (k: string, fallback: number): number => {
      const v = props[k] ?? fallback;
      if (typeof v === 'string' && v.includes('$')) return fallback;
      const n = Number(v);
      if (Number.isNaN(n)) throw new Error(`${k} doit être un nombre`);
      return n;
    };

    const count = Math.round(numVal('count', 24));
    const life = Math.round(numVal('life', 60));
    const size = numVal('size', 5);
    const speed = numVal('speed', 2);
    const opacity = numVal('opacity', 100);
    const endOpacity = numVal('endOpacity', 0);
    const spread = numVal('spread', 30);

    if (count < 1 || count > 500) throw new Error('count doit être entre 1 et 500');
    if (life < 1 || size <= 0 || speed < 0) {
      throw new Error('life et size doivent être positifs et speed ne peut pas être négatif');
    }
    if (opacity < 0 || opacity > 100 || endOpacity < 0 || endOpacity > 100) {
      throw new Error('opacity et endOpacity doivent être entre 0 et 100');
    }
    if (spread < 0) throw new Error('spread ne peut pas être négatif');

    let direction: string | number = (props.direction as string | number) ?? 'up';
    if (!['up', 'down', 'left', 'right', 'random', 'all'].includes(String(direction))) {
      const d = Number(direction);
      if (Number.isNaN(d)) {
        throw new Error('direction accepte up, down, left, right, random, all ou un angle');
      }
      direction = d;
    }

    const visible = props.visible === undefined ? true : Boolean(props.visible);
    const loop = props.loop === undefined ? fnName !== 'explosion' : Boolean(props.loop);
    if (props.visible !== undefined && typeof props.visible !== 'boolean') {
      throw new Error('visible et loop acceptent true ou false');
    }
    if (props.loop !== undefined && typeof props.loop !== 'boolean') {
      throw new Error('visible et loop acceptent true ou false');
    }

    const obj: Mo2Object = {
      _id: nextId('ptc'),
      _ligne: lineNum,
      _procedes_bruts: { ...props },
      fonction: fnName,
      famille: 'particule',
      name: props.name !== undefined ? String(props.name) : null,
      px: numVal('px', 0),
      py: numVal('py', 0),
      pz: numVal('pz', 0),
      x: 1,
      y: 1,
      z: 1,
      couleur,
      border: [0, 0, 0],
      borderSize: 0,
      opacity,
      rotation: numVal('rotation', 0),
      rotationX: 0,
      rotationY: 0,
      rotationZ: 0,
      visible,
      layer: Math.round(numVal('layer', 5)),
      shadow: false,
      round: 0,
      fill: true,
      light: false,
      wireframe: false,
      count,
      size,
      speed,
      direction,
      life,
      gravity: numVal('gravity', 0.05),
      spread,
      loop,
      attach: props.attach !== undefined ? String(props.attach) : undefined,
      endColor,
      endSize: numVal('endSize', 1),
      endOpacity,
      particles: [],
      _started: false,
      _next_emit: 0,
    };
    return { kind: 'object', object: obj };
  }

  if (fnName === 'particle') {
    if (!props.target) throw new Error('procédé obligatoire manquant : target');
    if (!props.action) throw new Error('procédé obligatoire manquant : action');
    const action = String(props.action);
    if (!['hide', 'show', 'destroy', 'restart'].includes(action)) {
      throw new Error('action accepte hide, show, destroy ou restart');
    }
    return {
      kind: 'particle_action',
      target: String(props.target),
      action: action as 'hide' | 'show' | 'destroy' | 'restart',
    };
  }

  // Family 1 & 2: 2D planes and 3D solids
  if (SHAPE_SET.has(fnName)) {
    const isSolid = SOLID_SET.has(fnName);
    const required = isSolid ? ['px', 'py', 'pz', 'x', 'y', 'z'] : ['px', 'py', 'x', 'y'];

    if (!isSolid && 'z' in props) throw new Error("le procédé z n'est pas possible dans cette famille");
    if (!isSolid && 'pz' in props) throw new Error("le procédé pz n'est pas possible dans cette famille");

    const common = new Set(['name', 'color', 'border', 'borderSize', 'opacity', 'rotation', 'visible', 'layer', 'shadow']);
    const planeOnly = new Set(['round', 'fill']);
    const solidOnly = new Set(['rotationX', 'rotationY', 'rotationZ', 'light', 'wireframe']);
    const allowed = new Set([...required, ...common, ...(isSolid ? solidOnly : planeOnly)]);

    for (const k of Object.keys(props)) {
      if (!allowed.has(k)) {
        throw new Error(`le procédé ${k} n'est pas possible dans cette famille`);
      }
    }

    const reqValues: Record<string, number> = { px: 0, py: 0, pz: 0, x: 1, y: 1, z: 1 };
    for (const k of required) {
      if (!(k in props)) throw new Error(`procede obligatoire manquant : ${k}`);
      const v = props[k];
      if (typeof v === 'string' && v.includes('$')) {
        reqValues[k] = 1;
      } else if (typeof v === 'number' && Number.isFinite(v)) {
        reqValues[k] = v;
      } else {
        throw new Error(`${k} doit etre un nombre`);
      }
    }

    const dims = isSolid ? ['x', 'y', 'z'] : ['x', 'y'];
    if (dims.some((d) => reqValues[d] <= 0)) {
      throw new Error('les dimensions doivent etre superieures a zero');
    }
    if (isSolid && reqValues.pz < 0) {
      throw new Error('pz doit etre positif ou egal a zero');
    }

    const couleur: RGB =
      props.color !== undefined && !String(props.color).includes('$')
        ? parseColor(String(props.color))
        : [255, 255, 255];
    const border: RGB =
      props.border !== undefined && !String(props.border).includes('$')
        ? parseColor(String(props.border))
        : [0, 0, 0];

    const boolProp = (k: string, fallback: boolean): boolean => {
      if (!(k in props)) return fallback;
      const v = props[k];
      if (typeof v === 'string' && v.includes('$')) return fallback;
      if (typeof v !== 'boolean') throw new Error(`${k} accepte true ou false`);
      return v;
    };

    const numProp = (k: string, fallback: number): number => {
      if (!(k in props)) return fallback;
      const v = props[k];
      if (typeof v === 'string' && v.includes('$')) return 0;
      const n = Number(v);
      if (Number.isNaN(n)) throw new Error(`${k} doit etre un nombre`);
      return n;
    };

    const rotation = numProp('rotation', 0);
    const rotationZ = 'rotationZ' in props ? numProp('rotationZ', 0) : isSolid && rotation !== 0 ? rotation : 0;
    const borderSize = numProp('borderSize', 2);
    const opacity = numProp('opacity', 100);
    const round = numProp('round', 0);

    if (borderSize < 0 || opacity < 0 || opacity > 100 || round < 0) {
      throw new Error('borderSize/round doivent etre positifs et opacity entre 0 et 100');
    }

    const obj: Mo2Object = {
      _id: nextId(isSolid ? 'obj3d' : 'obj2d'),
      _ligne: lineNum,
      _procedes_bruts: { ...props },
      fonction: fnName,
      famille: isSolid ? 'solide' : 'plane',
      name: props.name !== undefined ? String(props.name) : null,
      px: reqValues.px,
      py: reqValues.py,
      pz: reqValues.pz,
      x: reqValues.x,
      y: reqValues.y,
      z: reqValues.z,
      couleur,
      border,
      borderSize,
      opacity,
      rotation,
      rotationX: numProp('rotationX', 0),
      rotationY: numProp('rotationY', 0),
      rotationZ,
      visible: boolProp('visible', true),
      layer: numProp('layer', 0),
      shadow: boolProp('shadow', false),
      round,
      fill: boolProp('fill', true),
      light: boolProp('light', true),
      wireframe: boolProp('wireframe', false),
    };
    return { kind: 'object', object: obj };
  }

  // List operations
  if (fnName === 'add' || fnName === 'remove') {
    if (!('target' in props)) throw new Error('procede obligatoire manquant : target');
    if (!('value' in props)) throw new Error('procede obligatoire manquant : value');
    return {
      kind: 'list',
      fonction: fnName,
      target: String(props.target),
      value: props.value,
    };
  }

  // Game commands
  if (!GAME_COMMANDS.has(fnName)) {
    throw new Error(`fonction inconnue : ${fnName}`);
  }

  const required = REQUIRED_GAME_PROPS[fnName] ?? [];
  for (const r of required) {
    if (!(r in props)) throw new Error(`procede obligatoire manquant : ${r}`);
  }

  const cmd: Mo2Command = {
    _id: nextId('cmd'),
    _ligne: lineNum,
    _procedes_bruts: { ...props },
    fonction: fnName,
    famille: 'jeu',
    ...props,
  };

  const setDefault = (k: string, v: unknown) => {
    if (!(k in cmd)) cmd[k] = v;
  };

  if (fnName === 'window') {
    setDefault('x', 800);
    setDefault('y', 600);
    setDefault('title', 'Mon_Jeu');
    setDefault('color', 'white');
  } else if (fnName === 'game') {
    setDefault('fps', 60);
    setDefault('fullscreen', false);
  } else if (fnName === 'background') {
    setDefault('color', 'white');
    setDefault('opacity', 100);
    setDefault('layer', 0);
  } else if (fnName === 'grid') {
    setDefault('px', 0);
    setDefault('py', 0);
    setDefault('x', 800);
    setDefault('y', 600);
    setDefault('size', 50);
    setDefault('color', 'gray');
    setDefault('borderSize', 1);
    setDefault('visible', true);
  } else if (fnName === 'text') {
    setDefault('color', 'black');
    setDefault('size', 20);
    setDefault('opacity', 100);
    setDefault('visible', true);
    setDefault('layer', 10);
    setDefault('rotation', 0);
    setDefault('shadow', false);
    if (typeof cmd.content === 'string' && !cmd.content.includes('$')) {
      cmd.content = unquoteIfString(cmd.content);
    }
  } else if (fnName === 'button') {
    setDefault('color', 'white');
    setDefault('border', 'black');
    setDefault('borderSize', 2);
    setDefault('round', 10);
    setDefault('size', 20);
    setDefault('visible', true);
    setDefault('layer', 10);
    setDefault('opacity', 100);
    if (typeof cmd.content === 'string' && !cmd.content.includes('$')) {
      cmd.content = unquoteIfString(cmd.content);
    }
  } else if (fnName === 'bar') {
    setDefault('color', 'red');
    setDefault('border', 'black');
    setDefault('borderSize', 2);
    setDefault('visible', true);
    setDefault('layer', 10);
  } else if (fnName === 'move' || fnName === 'bounce' || fnName === 'follow' || fnName === 'patrol') {
    setDefault('vx', fnName === 'bounce' ? 3 : 0);
    setDefault('vy', fnName === 'bounce' ? 3 : 0);
    setDefault('vz', 0);
    setDefault('speed', 2);
  } else if (fnName === 'rotate') {
    setDefault('speed', 1);
  } else if (fnName === 'player') {
    setDefault('speed', 5);
    setDefault('keys', 'arrows');
  } else if (fnName === 'jump') {
    setDefault('power', 10);
    setDefault('key', 'space');
    setDefault('gravity', true);
  } else if (fnName === 'mouse') {
    setDefault('follow', true);
  } else if (fnName === 'gravity') {
    setDefault('power', 1);
    setDefault('direction', 'down');
  } else if (fnName === 'physics') {
    setDefault('bounce', 0);
    setDefault('friction', 0);
    setDefault('mass', 1);
  } else if (fnName === 'camera') {
    setDefault('px', 0);
    setDefault('py', 0);
    setDefault('pz', 0);
    setDefault('rotationX', 0);
    setDefault('rotationY', 0);
    setDefault('zoom', 100);
    setDefault('speed', 5);
  } else if (fnName === 'shake') {
    setDefault('power', 5);
    setDefault('time', 20);
  } else if (fnName === 'light') {
    setDefault('pz', 0);
    setDefault('color', 'white');
    setDefault('power', 100);
    setDefault('visible', true);
  } else if (fnName === 'ambient') {
    setDefault('color', 'white');
    setDefault('power', 50);
  } else if (fnName === 'sound') {
    setDefault('volume', 100);
    setDefault('loop', false);
  } else if (fnName === 'music') {
    setDefault('volume', 50);
    setDefault('loop', true);
  } else if (fnName === 'ifTouch') {
    setDefault('action', 'hide');
    setDefault('score', 0);
    setDefault('life', 0);
    setDefault('sound', 'none');
  } else if (fnName === 'spawn') {
    setDefault('time', 0);
    setDefault('px', 'random');
    setDefault('py', 'random');
  } else if (fnName === 'destroy') {
    setDefault('time', 0);
  } else if (fnName === 'blink') {
    setDefault('speed', 10);
  } else if (fnName === 'pulse') {
    setDefault('size', 10);
    setDefault('speed', 5);
  } else if (fnName === 'fade') {
    setDefault('time', 60);
  } else if (fnName === 'animate') {
    setDefault('time', 60);
    setDefault('loop', false);
  }

  if (
    'color' in cmd &&
    (SCENE_COMMANDS.has(fnName) || UI_COMMANDS.has(fnName) || LIGHT_COMMANDS.has(fnName) || fnName === 'window') &&
    !String(cmd.color).includes('$')
  ) {
    cmd.couleur = parseColor(String(cmd.color));
  }
  if ('border' in cmd && !String(cmd.border).includes('$')) {
    cmd.bord = parseColor(String(cmd.border));
  }

  return { kind: 'command', command: cmd };
}

function walkNodes(nodes: AstNode[]): AstNode[] {
  const out: AstNode[] = [];
  for (const node of nodes) {
    out.push(node);
    if (node.type === 'if') {
      for (const b of node.branches) {
        out.push(...walkNodes(b.corps));
      }
    } else if (node.type === 'while' || node.type === 'for' || node.type === 'repeat' || node.type === 'every' || node.type === 'function_def') {
      out.push(...walkNodes(node.corps));
    }
  }
  return out;
}

export function validateAst(nodes: AstNode[]): Record<string, number> {
  const reserved = new Set([
    ...GAME_COMMANDS,
    ...PLANE_SET,
    ...SOLID_SET,
    ...PARTICLE_SET,
    'show',
    'if',
    'else',
    'while',
    'for',
    'repeat',
    'every',
    'break',
    'continue',
    'return',
    'add',
    'remove',
    'random',
    'touch',
  ]);
  const topLevelFns = new Set(nodes.filter((n) => n.type === 'function_def'));
  for (const node of walkNodes(nodes)) {
    if (node.type === 'function_def' && !topLevelFns.has(node)) {
      throw new ErreurMo2D(node.ligne, "une fonction d'appel doit être définie au niveau principal.");
    }
  }

  const definitions: Record<string, number> = {};
  const variableNames = new Set(['score', 'life', 'timer']);

  for (const node of walkNodes(nodes)) {
    if (node.type === 'function_def') {
      if (node.nom in definitions) {
        throw new ErreurMo2D(
          node.ligne,
          `la fonction d'appel ${node.nom} existe déjà, créée ligne ${definitions[node.nom]}.`
        );
      }
      if (reserved.has(node.nom)) {
        throw new ErreurMo2D(node.ligne, `le nom ${node.nom} est réservé par le moteur.`);
      }
      definitions[node.nom] = node.ligne;
    } else if (node.type === 'instruction') {
      const m = /^\s*([A-Za-z_][A-Za-z0-9_]*)\s*<</.exec(node.texte);
      if (m) variableNames.add(m[1]);
    }
  }

  for (const node of nodes) {
    if (node.type === 'function_def' && variableNames.has(node.nom)) {
      throw new ErreurMo2D(node.ligne, `le nom ${node.nom} est déjà utilisé par une variable.`);
    }
  }

  function checkBody(body: AstNode[], inFn: boolean, inLoop: boolean) {
    for (const node of body) {
      if (node.type === 'return' && !inFn) {
        throw new ErreurMo2D(node.ligne, "return utilisé en dehors d'une fonction d'appel.");
      }
      if ((node.type === 'break' || node.type === 'continue') && !inLoop) {
        throw new ErreurMo2D(node.ligne, `${node.type} utilisé en dehors d'une boucle.`);
      }
      if (node.type === 'call') {
        const defLine = definitions[node.nom];
        if (defLine === undefined || defLine > node.ligne) {
          throw new ErreurMo2D(
            node.ligne,
            `la fonction d'appel ${node.nom} n'existe pas. Crée-la avec !${node.nom} : { ... } avant de l'appeler.`
          );
        }
      }
      if (node.type === 'instruction') {
        const m = /^\s*[A-Za-z_][A-Za-z0-9_]*\s*<<\s*([A-Za-z_][A-Za-z0-9_]*)\s*;$/.exec(node.texte);
        if (m && m[1] in definitions && definitions[m[1]] > node.ligne) {
          throw new ErreurMo2D(
            node.ligne,
            `la fonction d'appel ${m[1]} n'existe pas encore.`
          );
        }
      }
      if (node.type === 'if') {
        for (const b of node.branches) {
          checkBody(b.corps, inFn, inLoop);
        }
      } else if (node.type === 'while' || node.type === 'for' || node.type === 'repeat') {
        checkBody(node.corps, inFn, true);
      } else if (node.type === 'every') {
        checkBody(node.corps, inFn, inLoop);
      } else if (node.type === 'function_def') {
        checkBody(node.corps, true, false);
      }
    }
  }

  checkBody(nodes, false, false);
  return definitions;
}

function emitOps(nodes: AstNode[]): BytecodeOp[] {
  const ops: BytecodeOp[] = [];
  for (const node of nodes) {
    if (node.type === 'function_def') continue;
    if (node.type === 'if') {
      ops.push({
        op: 'BRANCH',
        line: node.ligne,
        branches: node.branches.map((b) => ({
          condition: b.condition,
          line: b.ligne,
          code: emitOps(b.corps),
        })),
      });
    } else if (node.type === 'while' || node.type === 'for' || node.type === 'repeat' || node.type === 'every') {
      ops.push({
        op: node.type.toUpperCase() as 'WHILE' | 'FOR' | 'REPEAT' | 'EVERY',
        line: node.ligne,
        properties: { ...node.procedes },
        code: emitOps(node.corps),
      });
    } else if (node.type === 'instruction') {
      ops.push({ op: 'INSTRUCTION', line: node.ligne, source: node.texte });
    } else if (node.type === 'show') {
      ops.push({ op: 'SHOW', line: node.ligne, source: node.texte });
    } else if (node.type === 'call') {
      ops.push({ op: 'CALL', line: node.ligne, name: node.nom });
    } else if (node.type === 'return') {
      ops.push({ op: 'RETURN', line: node.ligne, expression: node.expression });
    } else if (node.type === 'break') {
      ops.push({ op: 'BREAK', line: node.ligne });
    } else if (node.type === 'continue') {
      ops.push({ op: 'CONTINUE', line: node.ligne });
    }
  }
  return ops;
}

async function sha256Hex(input: string): Promise<string> {
  if (typeof crypto !== 'undefined' && crypto.subtle) {
    const buf = await crypto.subtle.digest('SHA-256', new TextEncoder().encode(input));
    return Array.from(new Uint8Array(buf))
      .map((b) => b.toString(16).padStart(2, '0'))
      .join('');
  }
  // Simple fallback checksum when SubtleCrypto is unavailable
  let h = 2166136261;
  for (let i = 0; i < input.length; i++) {
    h ^= input.charCodeAt(i);
    h = Math.imul(h, 16777619);
  }
  return (h >>> 0).toString(16).padStart(8, '0');
}

export async function compileToBytecode(source: string, sourceName = 'mon_jeu.txt'): Promise<BytecodeArtifact> {
  const tree = parseStructure(source);
  validateAst(tree);
  const fnNodes = tree.filter((n): n is Extract<AstNode, { type: 'function_def' }> => n.type === 'function_def');
  const progNodes = tree.filter((n) => n.type !== 'function_def');
  const hash = await sha256Hex(source);

  return {
    format: 'mo2-3d-bytecode',
    bytecode_version: 1,
    language_version: 'V2',
    source_name: sourceName,
    source_sha256: hash,
    functions: fnNodes.map((fn) => ({
      op: 'FUNCTION',
      line: fn.ligne,
      name: fn.nom,
      code: emitOps(fn.corps),
    })),
    code: emitOps(progNodes),
    source,
    stats: {
      functions: fnNodes.length,
      instructions: walkNodes(progNodes).length,
      lines: source.split(/\r?\n/).length,
    },
  };
}
