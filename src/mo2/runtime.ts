import { parseColor } from './colors';
import {
  DEFAULT_HEIGHT,
  DEFAULT_WIDTH,
  MAX_CALL_DEPTH,
  MAX_LOOP_ITERATIONS,
} from './constants';
import {
  evalCondition,
  evalVariableExpression,
  parseAssignment,
  resolvePropertyExpression,
} from './expression';
import { parseLineInstruction, parseStructure, validateAst } from './parser';
import { ErreurMo2D } from './types';
import type {
  AstNode,
  FunctionDef,
  Mo2Command,
  Mo2Object,
  Mo2SceneState,
  Mo2Value,
} from './types';

class BreakSignal {}
class ContinueSignal {}
class ReturnSignal {
  constructor(public readonly value: Mo2Value | null) {}
}

export interface RuntimeHooks {
  onLog: (text: string) => void;
  onWarn: (text: string) => void;
}

const NUMERIC_PROPS = new Set([
  'px', 'py', 'pz', 'x', 'y', 'z', 'fps', 'size', 'value', 'max', 'speed', 'power',
  'volume', 'time', 'score', 'life', 'opacity', 'borderSize', 'round', 'layer',
  'vx', 'vy', 'vz', 'mass', 'friction', 'bounce', 'zoom', 'rotation', 'rotationX',
  'rotationY', 'rotationZ', 'count', 'spread', 'gravity', 'endSize', 'endOpacity',
]);

function rectsOverlap(a: Mo2Object, b: Mo2Object): boolean {
  const ax = Number(a.px || 0);
  const ay = Number(a.py || 0);
  const aw = Math.max(1, Number(a.x || 1));
  const ah = Math.max(1, Number(a.y || 1));
  const bx = Number(b.px || 0);
  const by = Number(b.py || 0);
  const bw = Math.max(1, Number(b.x || 1));
  const bh = Math.max(1, Number(b.y || 1));
  return ax < bx + bw && ax + aw > bx && ay < by + bh && ay + ah > by;
}

function unquote(val: Mo2Value): Mo2Value {
  if (typeof val === 'string' && val.length >= 2 && val.startsWith('"') && val.endsWith('"')) {
    return val.slice(1, -1);
  }
  return val;
}

export function refreshDynamicProperties(
  commands: Mo2Command[],
  objects: Mo2Object[],
  memory: Record<string, Mo2Value>
): void {
  const all = [...commands, ...objects];
  for (const el of all) {
    const raw = el._procedes_bruts;
    if (!raw) continue;
    for (const [key, val] of Object.entries(raw)) {
      if (typeof val !== 'string' || !val.includes('$')) continue;
      let resolved: Mo2Value;
      try {
        resolved = resolvePropertyExpression(val, memory, key);
      } catch (err) {
        throw new ErreurMo2D(
          el._ligne ?? 1,
          err instanceof Error ? err.message : String(err),
          'corrige la variable utilisée dans le procédé'
        );
      }
      const targetKey =
        key === 'color' ? 'couleur' : key === 'border' && el.famille === 'jeu' ? 'bord' : key;

      if (key === 'color' || key === 'border' || key === 'endColor') {
        try {
          (el as unknown as Record<string, unknown>)[targetKey] = parseColor(String(resolved));
        } catch (err) {
          throw new ErreurMo2D(
            el._ligne ?? 1,
            err instanceof Error ? err.message : String(err),
            'corrige la couleur ou sa variable'
          );
        }
      } else if (NUMERIC_PROPS.has(key)) {
        const n = Number(resolved);
        if (Number.isNaN(n)) {
          throw new ErreurMo2D(
            el._ligne ?? 1,
            `le procédé ${key} attend un nombre`,
            'corrige la valeur de la variable'
          );
        }
        (el as unknown as Record<string, unknown>)[targetKey] = n;
      } else {
        (el as unknown as Record<string, unknown>)[targetKey] = resolved;
      }
    }
  }
}

export function buildSceneFromSource(source: string, hooks: RuntimeHooks): Mo2SceneState {
  const tree = parseStructure(source);
  validateAst(tree);

  const functions: Record<string, FunctionDef> = {};
  const program: AstNode[] = [];
  for (const node of tree) {
    if (node.type === 'function_def') {
      functions[node.nom] = { corps: node.corps, ligne: node.ligne };
    } else {
      program.push(node);
    }
  }

  const scene: Mo2SceneState = {
    objects: [],
    commands: [],
    controls: [],
    memory: { score: 0, life: 3, timer: 60 },
    functions,
    names: {},
    state: {
      demarre: true,
      restart: false,
      quitter: false,
      fin: null,
      declenche: {},
      frame: 0,
      elapsedSeconds: 0,
      width: DEFAULT_WIDTH,
      height: DEFAULT_HEIGHT,
      fps: 60,
      title: 'Mon_Jeu',
    },
  };

  let callDepth = 0;

  const execCall = (name: string, line: number, runtime: boolean): Mo2Value | null => {
    const fn = scene.functions[name];
    if (!fn) {
      throw new ErreurMo2D(
        line,
        `la fonction d'appel ${name} n'existe pas. Crée-la avec !${name} : { ... } avant de l'appeler`
      );
    }
    if (callDepth >= MAX_CALL_DEPTH) {
      throw new ErreurMo2D(line, 'la limite de 10000 appels récursifs est dépassée');
    }
    callDepth++;
    try {
      try {
        execNodes(fn.corps, runtime, 0, false, true);
      } catch (sig) {
        if (sig instanceof ReturnSignal) return sig.value;
        throw sig;
      }
      return null;
    } finally {
      callDepth--;
    }
  };

  const execInstruction = (node: Extract<AstNode, { type: 'instruction' | 'show' }>, runtime: boolean) => {
    const line = node.ligne;
    // Substitute $i inside object names inside for loops (e.g. name=etoile$i)
    const text = node.texte.replace(/([A-Za-z_][A-Za-z0-9_]*)\$([A-Za-z_][A-Za-z0-9_]*)/g, (m, p1, p2) => {
      if (p2 in scene.memory) return `${p1}${String(scene.memory[p2])}`;
      return m;
    });

    try {
      // Assign from function call: var << myFn;
      const callAssign = /^([A-Za-z_][A-Za-z0-9_]*)\s*<<\s*([A-Za-z_][A-Za-z0-9_]*)\s*;$/.exec(text);
      if (callAssign && callAssign[2] in scene.functions) {
        const [, varName, fnName] = callAssign;
        const val = execCall(fnName, line, runtime);
        if (val === null) {
          throw new Error(`la fonction d'appel ${fnName} ne retourne aucune valeur`);
        }
        scene.memory[varName] = val;
        return;
      }

      // Variable assignment
      if (/^[A-Za-z_][A-Za-z0-9_]*\s*<</.test(text)) {
        const [name, val] = parseAssignment(text.slice(0, -1).trim(), scene.memory);
        scene.memory[name] = val;
        return;
      }

      // Console show($var)
      if (text.startsWith('show')) {
        const m = /^show\s*\(\s*\$([A-Za-z_][A-Za-z0-9_]*)\s*\)\s*;?$/.exec(text);
        if (!m) throw new Error('show attend un seul nom de variable precede de $');
        const varName = m[1];
        if (!(varName in scene.memory)) throw new Error(`la variable ${varName} n'existe pas`);
        const val = scene.memory[varName];
        const formatted = typeof val === 'boolean' ? (val ? 'true' : 'false') : Array.isArray(val) ? JSON.stringify(val) : String(val);
        hooks.onLog(`${varName} = ${formatted}`);
        return;
      }

      // File import (informational stub in browser runtime)
      if (/^import\s+/.test(text)) {
        hooks.onWarn(`Ligne ${line} : import de fichier local ignoré dans le navigateur (${text})`);
        return;
      }

      const parsed = parseLineInstruction(text, line);
      if (!parsed) return;

      if (parsed.kind === 'list') {
        const list = scene.memory[parsed.target];
        if (!Array.isArray(list)) {
          throw new Error(`la variable ${parsed.target} n'est pas une liste`);
        }
        let val = parsed.value;
        if (typeof val === 'string' && val.startsWith('$')) {
          val = resolvePropertyExpression(val, scene.memory, 'value');
        } else {
          val = unquote(val);
        }
        if (parsed.fonction === 'add') {
          list.push(val);
        } else {
          const idx = list.findIndex((item) => item === val);
          if (idx < 0) throw new Error(`la valeur à supprimer n'existe pas dans ${parsed.target}`);
          list.splice(idx, 1);
        }
        return;
      }

      if (parsed.kind === 'particle_action') {
        const target = scene.objects.find((o) => o.name === parsed.target && o.famille === 'particule');
        if (!target) throw new Error(`la particule ${parsed.target} n'existe pas`);
        if (parsed.action === 'hide') target.visible = false;
        else if (parsed.action === 'show') target.visible = true;
        else if (parsed.action === 'destroy') {
          target.visible = false;
          target.detruit = true;
          target.particles = [];
        } else if (parsed.action === 'restart') {
          target.visible = true;
          target.detruit = false;
          target.particles = [];
          target._started = false;
        }
        return;
      }

      if (parsed.kind === 'object') {
        const obj = parsed.object;
        // Capture current variables when instantiated inside a function call
        if (callDepth > 0 && (obj.famille === 'plane' || obj.famille === 'solide')) {
          refreshDynamicProperties([], [obj], scene.memory);
          obj._procedes_bruts = {};
        }
        if (obj.name && obj.name.includes('$')) {
          const resolvedName = String(resolvePropertyExpression(obj.name, scene.memory, 'name'));
          obj.name = resolvedName;
          if (obj._procedes_bruts) obj._procedes_bruts.name = resolvedName;
        }
        if (obj.name) {
          if (obj.name in scene.names) {
            if (runtime && scene.names[obj.name] === line) return;
            throw new Error(`nom déjà créé : ${obj.name} (créé ligne ${scene.names[obj.name]})`);
          }
          scene.names[obj.name] = line;
        }
        scene.objects.push(obj);
        return;
      }

      const cmd = parsed.command;
      if (cmd.fonction === 'destroy' && typeof cmd.target === 'string' && !cmd.time) {
        const target = scene.objects.find((o) => o.name === cmd.target && !o.detruit);
        if (!target) throw new Error(`le nom ${cmd.target} n'existe pas`);
        target.visible = false;
        target.detruit = true;
        delete scene.names[cmd.target];
        return;
      }
      if (cmd.fonction === 'window') {
        if (typeof cmd.x === 'number' && cmd.x > 0) scene.state.width = cmd.x;
        if (typeof cmd.y === 'number' && cmd.y > 0) scene.state.height = cmd.y;
        if (typeof cmd.title === 'string') scene.state.title = cmd.title;
      }
      if (cmd.fonction === 'game' && typeof cmd.fps === 'number' && cmd.fps > 0) {
        scene.state.fps = Math.min(120, Math.max(10, cmd.fps));
      }
      scene.commands.push(cmd);
    } catch (err) {
      if (err instanceof ErreurMo2D) throw err;
      throw new ErreurMo2D(line, err instanceof Error ? err.message : String(err));
    }
  };

  const execNodes = (
    nodes: AstNode[],
    runtime: boolean,
    depth: number,
    inLoop: boolean,
    inFn: boolean
  ) => {
    if (depth > 100) {
      throw new ErreurMo2D(1, 'imbrication de blocs trop profonde');
    }
    for (const node of nodes) {
      try {
        if (node.type === 'instruction' || node.type === 'show') {
          execInstruction(node, runtime);
        } else if (node.type === 'call') {
          execCall(node.nom, node.ligne, runtime);
        } else if (node.type === 'return') {
          if (!inFn) throw new ErreurMo2D(node.ligne, "return utilisé en dehors d'une fonction d'appel");
          const val = node.expression ? evalVariableExpression(node.expression, scene.memory) : null;
          throw new ReturnSignal(val);
        } else if (node.type === 'break') {
          if (!inLoop) throw new ErreurMo2D(node.ligne, "break utilisé hors d'une boucle");
          throw new BreakSignal();
        } else if (node.type === 'continue') {
          if (!inLoop) throw new ErreurMo2D(node.ligne, "continue utilisé hors d'une boucle");
          throw new ContinueSignal();
        } else if (node.type === 'if') {
          if (!runtime) {
            scene.controls.push({
              _id: `ctl_if_${node.ligne}_${scene.controls.length}`,
              fonction: '_if',
              famille: 'controle',
              branches: node.branches,
              ligne: node.ligne,
            });
          }
          for (const branch of node.branches) {
            if (branch.condition === null || evalCondition(branch.condition, scene.memory, scene.objects)) {
              execNodes(branch.corps, runtime, depth + 1, inLoop, inFn);
              break;
            }
          }
        } else if (node.type === 'every') {
          const seconds = Number(node.procedes.seconds ?? 1);
          if (seconds <= 0 || Number.isNaN(seconds)) {
            throw new Error('every seconds doit être supérieur à zéro');
          }
          scene.controls.push({
            _id: `ctl_ev_${node.ligne}_${scene.controls.length}`,
            fonction: '_every',
            famille: 'controle',
            secondes: seconds,
            corps: node.corps,
            ligne: node.ligne,
            _dernier: scene.state.elapsedSeconds,
            dans_fonction: inFn,
          });
        } else if (node.type === 'repeat') {
          const times = Math.floor(Number(node.procedes.times ?? node.procedes.count ?? 0));
          if (times < 0 || Number.isNaN(times)) throw new Error('repeat exige un nombre positif');
          if (times > MAX_LOOP_ITERATIONS) throw new Error('repeat dépasse 10000 tours');
          for (let i = 0; i < times; i++) {
            try {
              execNodes(node.corps, runtime, depth + 1, true, inFn);
            } catch (sig) {
              if (sig instanceof ContinueSignal) continue;
              if (sig instanceof BreakSignal) break;
              throw sig;
            }
          }
        } else if (node.type === 'while') {
          let count = 0;
          while (evalCondition(node.procedes.condition ?? null, scene.memory, scene.objects)) {
            count++;
            if (count > MAX_LOOP_ITERATIONS) throw new Error('while dépasse 10000 tours');
            try {
              execNodes(node.corps, runtime, depth + 1, true, inFn);
            } catch (sig) {
              if (sig instanceof ContinueSignal) continue;
              if (sig instanceof BreakSignal) break;
              throw sig;
            }
          }
        } else if (node.type === 'for') {
          const pattern = String(node.procedes.name ?? '');
          const m = /\$([A-Za-z_][A-Za-z0-9_]*)$/.exec(pattern);
          const varName = node.procedes.variable ?? (m ? m[1] : 'i');
          const from = Number(node.procedes.from ?? node.procedes.start ?? 0);
          const to = Number(node.procedes.to ?? node.procedes.end ?? 0);
          const step = Number(node.procedes.step ?? 1);
          if (step === 0 || Number.isNaN(step)) throw new Error('for step ne peut pas être zéro');
          const hadPrev = varName in scene.memory;
          const prevVal = scene.memory[varName];
          let count = 0;
          for (let v = from; step > 0 ? v < to : v > to; v += step) {
            count++;
            if (count > MAX_LOOP_ITERATIONS) throw new Error('for dépasse 10000 tours');
            scene.memory[varName] = v;
            try {
              execNodes(node.corps, runtime, depth + 1, true, inFn);
            } catch (sig) {
              if (sig instanceof ContinueSignal) continue;
              if (sig instanceof BreakSignal) break;
              throw sig;
            }
          }
          if (hadPrev) scene.memory[varName] = prevVal;
          else delete scene.memory[varName];
        }
      } catch (err) {
        if (err instanceof BreakSignal || err instanceof ContinueSignal || err instanceof ReturnSignal) {
          throw err;
        }
        if (err instanceof ErreurMo2D) throw err;
        throw new ErreurMo2D(node.ligne, err instanceof Error ? err.message : String(err));
      }
    }
  };

  execNodes(program, false, 0, false, false);
  refreshDynamicProperties(scene.commands, scene.objects, scene.memory);

  // Store executor for runtime control blocks (`every` and `if`)
  (scene as Mo2SceneState & { _execNodes?: typeof execNodes })._execNodes = execNodes;
  return scene;
}

export function applyAction(
  action: string,
  target: Mo2Object | null,
  scene: Mo2SceneState
): void {
  if ((action === 'hide' || action === 'show' || action === 'destroy') && target) {
    target.visible = action === 'show';
    if (action === 'destroy') {
      target.detruit = true;
    }
  } else if (action === 'start') {
    scene.state.demarre = true;
  } else if (action === 'restart') {
    scene.state.restart = true;
  } else if (action === 'quit') {
    scene.state.quitter = true;
  } else if (action === 'win' || action === 'gameover') {
    scene.state.fin = action;
  } else if (action === 'jump' && target) {
    target.vitesse_saut = -Number(target.jump_power ?? 10);
  }
}

export function stepScene(
  scene: Mo2SceneState,
  keys: Set<string>,
  mousePos: { x: number; y: number },
  dtSeconds: number
): void {
  const { objects, commands, controls, memory, state } = scene;
  const frame = state.frame;
  state.elapsedSeconds += dtSeconds;

  // Execute runtime controls (`if`, `every`)
  const execNodes = (scene as Mo2SceneState & {
    _execNodes?: (nodes: AstNode[], runtime: boolean, depth: number, inLoop: boolean, inFn: boolean) => void;
  })._execNodes;

  if (execNodes) {
    for (const ctl of controls) {
      if (ctl.fonction === '_every') {
        const interval = Number(ctl.secondes ?? 1);
        const last = Number(ctl._dernier ?? 0);
        if (interval > 0 && state.elapsedSeconds - last >= interval) {
          ctl._dernier = state.elapsedSeconds;
          execNodes(ctl.corps as AstNode[], true, 0, false, Boolean(ctl.dans_fonction));
        }
      } else if (ctl.fonction === '_if') {
        const branches = ctl.branches as Array<{ condition: string | null; corps: AstNode[] }>;
        for (const br of branches) {
          if (br.condition === null || evalCondition(br.condition, memory, objects)) {
            execNodes(br.corps, true, 0, false, false);
            break;
          }
        }
      }
    }
  }

  refreshDynamicProperties(commands, objects, memory);

  // Update particles
  for (const emitter of objects) {
    if (emitter.famille !== 'particule') continue;
    if (emitter.attach) {
      const target = objects.find((o) => o.name === emitter.attach && o.famille !== 'particule');
      if (target) {
        emitter.px = target.px + target.x / 2;
        emitter.py = target.py + target.y / 2;
        emitter.pz = target.pz;
      }
    }
    if (!emitter.visible || emitter.detruit) continue;
    const list = (emitter.particles ??= []);
    const grav = Number(emitter.gravity ?? 0.05);
    for (const p of list) {
      p.px += p.vx;
      p.py += p.vy;
      p.pz += p.vz;
      p.vy += grav;
      p.age += 1;
    }
    emitter.particles = list.filter((p) => p.age < p.life);
    const life = Math.max(1, Number(emitter.life ?? 60));
    if (!emitter._started || (emitter.loop && frame >= (emitter._next_emit ?? 0))) {
      const dir = emitter.direction ?? 'up';
      let baseAngle = Math.random() * Math.PI * 2;
      if (dir === 'up') baseAngle = -Math.PI / 2;
      else if (dir === 'down') baseAngle = Math.PI / 2;
      else if (dir === 'left') baseAngle = Math.PI;
      else if (dir === 'right') baseAngle = 0;
      else if (typeof dir === 'number') baseAngle = (dir * Math.PI) / 180;

      const spread = Number(emitter.spread ?? 30);
      const count = Math.min(200, Math.max(1, Number(emitter.count ?? 24)));
      const spd = Number(emitter.speed ?? 2);
      const sz = Number(emitter.size ?? 5);

      for (let i = 0; i < count; i++) {
        const angle = baseAngle + (((Math.random() * 2 - 1) * spread) * Math.PI) / 180;
        const v = (0.35 + Math.random() * 0.65) * spd;
        emitter.particles.push({
          px: emitter.px,
          py: emitter.py,
          pz: emitter.pz,
          vx: Math.cos(angle) * v,
          vy: Math.sin(angle) * v,
          vz: (Math.random() * 0.8 - 0.4) * v,
          age: 0,
          life,
          size: sz,
        });
      }
      emitter._started = true;
      emitter._next_emit = frame + Math.max(1, Math.floor(life / 3));
    }
  }

  const byName = new Map<string, Mo2Object>();
  for (const o of objects) {
    if (o.name && !o.detruit) byName.set(o.name, o);
  }
  const initialPos = new Map<Mo2Object, [number, number]>();
  for (const o of objects) initialPos.set(o, [o.px, o.py]);

  const solidWalls = commands
    .filter((c) => c.fonction === 'solid')
    .map((c) => byName.get(String(c.target)))
    .filter((o): o is Mo2Object => Boolean(o));

  const W = state.width;
  const H = state.height;

  for (const cmd of commands) {
    const f = cmd.fonction;
    const target = typeof cmd.target === 'string' ? byName.get(cmd.target) ?? null : null;

    if (f === 'move' && target) {
      target.px += Number(cmd.vx ?? 0);
      target.py += Number(cmd.vy ?? 0);
      if (target.famille === 'solide') target.pz += Number(cmd.vz ?? 0);
    } else if (f === 'bounce' && target) {
      let vx = Number(cmd.vx ?? 3);
      let vy = Number(cmd.vy ?? 3);
      target.px += vx;
      target.py += vy;
      if (target.px < 0 || target.px + target.x > W) cmd.vx = -vx;
      if (target.py < 0 || target.py + target.y > H) cmd.vy = -vy;
    } else if (f === 'rotate' && target) {
      const spd = Number(cmd.speed ?? 1);
      if (target.famille === 'solide') target.rotationY += spd;
      else target.rotation += spd;
    } else if (f === 'follow' && target) {
      const other = typeof cmd.with === 'string' ? byName.get(cmd.with) : undefined;
      if (other) {
        const spd = Number(cmd.speed ?? 2);
        target.px += Math.max(-spd, Math.min(spd, other.px - target.px));
        target.py += Math.max(-spd, Math.min(spd, other.py - target.py));
      }
    } else if (f === 'patrol' && target) {
      if (!('patrol_start' in cmd)) {
        cmd.patrol_start = [Number(cmd.px ?? target.px), Number(cmd.py ?? target.py)];
        cmd.patrol_dir = 1;
        cmd.patrol_dist = 0;
        const [sx, sy] = cmd.patrol_start as [number, number];
        target.px = sx;
        target.py = sy;
      }
      const dx = Number(cmd.x ?? 300);
      const dy = Number(cmd.y ?? 0);
      const dist = Math.max(1, Math.hypot(dx, dy));
      const spd = Number(cmd.speed ?? 2) * Number(cmd.patrol_dir ?? 1);
      target.px += (dx / dist) * spd;
      target.py += (dy / dist) * spd;
      let traveled = Number(cmd.patrol_dist ?? 0) + spd;
      if (traveled >= dist || traveled <= 0) {
        cmd.patrol_dir = -Number(cmd.patrol_dir ?? 1);
        traveled = Math.max(0, Math.min(dist, traveled));
      }
      cmd.patrol_dist = traveled;
    } else if (f === 'player' && target) {
      const spd = Number(cmd.speed ?? 5);
      const mode = String(cmd.keys ?? 'arrows');
      if (mode === 'arrows') {
        if (keys.has('ArrowLeft')) target.px -= spd;
        if (keys.has('ArrowRight')) target.px += spd;
        if (keys.has('ArrowUp')) target.py -= spd;
        if (keys.has('ArrowDown')) target.py += spd;
      } else {
        if (keys.has('a') || keys.has('A') || keys.has('q') || keys.has('Q')) target.px -= spd;
        if (keys.has('d') || keys.has('D')) target.px += spd;
        if (keys.has('w') || keys.has('W') || keys.has('z') || keys.has('Z')) target.py -= spd;
        if (keys.has('s') || keys.has('S')) target.py += spd;
      }
    } else if (f === 'mouse' && target && cmd.follow !== false) {
      target.px = mousePos.x - target.x / 2;
      target.py = mousePos.y - target.y / 2;
    } else if (f === 'gravity' && target) {
      const force = Number(cmd.power ?? 1);
      const dir = String(cmd.direction ?? 'down');
      if (dir === 'down') target.py += force;
      else if (dir === 'up') target.py -= force;
      else if (dir === 'left') target.px -= force;
      else if (dir === 'right') target.px += force;
    } else if (f === 'jump' && target) {
      target.jump_power = Number(cmd.power ?? 10);
      const keyName = String(cmd.key ?? 'space').toLowerCase();
      const jumpKeyPressed =
        (keyName === 'space' && keys.has(' ')) || keys.has(keyName);
      if (jumpKeyPressed && (target.vitesse_saut === null || target.vitesse_saut === undefined)) {
        target.vitesse_saut = -target.jump_power;
      }
      if (target.vitesse_saut !== null && target.vitesse_saut !== undefined) {
        target.py += target.vitesse_saut;
        if (cmd.gravity !== false) target.vitesse_saut += 0.5;
        if (target.vitesse_saut >= 0) {
          for (const wall of solidWalls) {
            if (rectsOverlap(target, wall)) {
              target.py = wall.py - target.y;
              target.vitesse_saut = null;
              break;
            }
          }
        }
        const floorY = target.sol_y ?? H - target.y;
        if (target.py >= floorY) {
          target.py = floorY;
          target.vitesse_saut = null;
        }
      }
    } else if (f === 'blink' && target) {
      target.visible = Math.floor(frame / Math.max(1, Number(cmd.speed ?? 10))) % 2 === 0;
    } else if (f === 'pulse' && target) {
      const amp = Number(cmd.size ?? 10);
      const spd = Number(cmd.speed ?? 5);
      const factor = 1 + (Math.sin((frame * spd) / 30) * amp) / 100;
      if (!('base_size' in cmd)) cmd.base_size = [target.x, target.y];
      const [bx, by] = cmd.base_size as [number, number];
      target.x = Math.max(1, Math.round(bx * factor));
      target.y = Math.max(1, Math.round(by * factor));
    } else if (f === 'fade' && target) {
      if (!('_debut' in cmd)) cmd._debut = frame;
      if (!('opacity_start' in cmd)) cmd.opacity_start = target.opacity;
      const start = Number(cmd._debut);
      const opStart = Number(cmd.opacity_start);
      const dur = Math.max(1, Number(cmd.time ?? 60));
      const t = Math.min(1, (frame - start) / dur);
      target.opacity = Math.max(0, Math.min(100, opStart + (Number(cmd.opacity) - opStart) * t));
    } else if (f === 'animate' && target) {
      const dur = Math.max(1, Number(cmd.time ?? 60));
      if (!('_debut' in cmd)) cmd._debut = frame;
      if (!('depart' in cmd)) cmd.depart = [target.px, target.py];
      const [dx0, dy0] = cmd.depart as [number, number];
      const prog = (frame - Number(cmd._debut)) / dur;
      let t = Math.min(1, prog);
      if (cmd.loop) {
        const cycle = Math.floor(prog);
        t = prog % 1;
        if (cycle % 2 === 1) t = 1 - t;
      }
      const destX = Number(cmd.px ?? cmd.x ?? dx0);
      const destY = Number(cmd.py ?? cmd.y ?? dy0);
      target.px = dx0 + (destX - dx0) * t;
      target.py = dy0 + (destY - dy0) * t;
    } else if (f === 'physics' && target) {
      target.px += Number(target.vx ?? 0);
      target.py += Number(target.vy ?? 0);
      const friction = Math.max(0, Math.min(100, Number(cmd.friction ?? 0))) / 100;
      target.vx = Number(target.vx ?? 0) * (1 - friction);
      target.vy = Number(target.vy ?? 0) * (1 - friction);
      for (const wall of solidWalls) {
        if (rectsOverlap(target, wall)) {
          if (target.vy > 0) target.py = wall.py - target.y;
          else if (target.vy < 0) target.py = wall.py + wall.y;
          target.vy = (-target.vy * Math.max(0, Math.min(100, Number(cmd.bounce ?? 0)))) / 100;
          if (Math.abs(target.vy) < 0.5) target.vy = 0;
        }
      }
    }
  }

  // Solid wall blocking
  for (const obj of objects) {
    if (obj.famille === 'particule' || solidWalls.includes(obj) || !obj.visible || obj.detruit) continue;
    const prev = initialPos.get(obj) ?? [obj.px, obj.py];
    for (const wall of solidWalls) {
      if (rectsOverlap(obj, wall)) {
        const prevBottom = prev[1] + obj.y;
        if (prevBottom <= wall.py + Math.max(4, Math.abs(obj.py - prev[1]) + 4)) {
          obj.py = wall.py - obj.y;
          obj.vitesse_saut = null;
          obj.vy = 0;
        } else {
          obj.px = prev[0];
          obj.py = prev[1];
        }
      }
    }
  }

  // Explicit collision pairs
  for (const cmd of commands) {
    if (cmd.fonction === 'collision') {
      const target = typeof cmd.target === 'string' ? byName.get(cmd.target) : undefined;
      const other = typeof cmd.with === 'string' ? byName.get(cmd.with) : undefined;
      if (target && other && rectsOverlap(target, other)) {
        target.py = Math.min(target.py, other.py - target.y);
        target.vitesse_saut = null;
      }
    }
  }

  // Clamp 2D planes inside viewport floor
  for (const obj of objects) {
    if (obj.famille === 'plane' && obj.py + obj.y > H) {
      obj.py = H - obj.y;
    }
  }

  // Events
  for (const cmd of commands) {
    const f = cmd.fonction;
    const target = typeof cmd.target === 'string' ? byName.get(cmd.target) ?? null : null;
    if (f === 'ifTouch') {
      const other = typeof cmd.with === 'string' ? byName.get(cmd.with) ?? null : null;
      const key = `touch:${cmd._id}`;
      if (target && other && rectsOverlap(target, other) && !state.declenche[key]) {
        state.declenche[key] = true;
        applyAction(String(cmd.action ?? 'hide'), other, scene);
        if (typeof memory.score === 'number') memory.score += Number(cmd.score ?? 0);
        if (typeof memory.life === 'number') memory.life += Number(cmd.life ?? 0);
      }
    } else if (f === 'ifScore') {
      if (typeof memory.score === 'number' && memory.score >= Number(cmd.value ?? 0)) {
        applyAction(String(cmd.action ?? ''), null, scene);
      }
    } else if (f === 'ifTimer') {
      if (typeof memory.timer === 'number' && memory.timer <= Number(cmd.value ?? 0)) {
        applyAction(String(cmd.action ?? ''), null, scene);
      }
    } else if (f === 'destroy' && target && frame >= Number(cmd.time ?? 0) && !cmd._done) {
      target.visible = false;
      target.detruit = true;
      cmd._done = true;
    } else if (f === 'spawn' && target && frame >= Number(cmd.time ?? 0) && !cmd._done) {
      target.visible = true;
      target.detruit = false;
      if (cmd.px === 'random') target.px = Math.floor(Math.random() * Math.max(1, W - target.x));
      else if (typeof cmd.px === 'number') target.px = cmd.px;
      if (cmd.py === 'random') target.py = Math.floor(Math.random() * Math.max(1, H - target.y));
      else if (typeof cmd.py === 'number') target.py = cmd.py;
      cmd._done = true;
    }
  }

  state.frame += 1;
}

export function handleSceneClick(
  scene: Mo2SceneState,
  x: number,
  y: number
): boolean {
  const buttons = scene.commands.filter((c) => c.fonction === 'button' && c.visible !== false);
  for (const btn of buttons) {
    const bx = Number(btn.px ?? 0);
    const by = Number(btn.py ?? 0);
    const bw = Number(btn.x ?? 100);
    const bh = Number(btn.y ?? 40);
    if (x >= bx && x <= bx + bw && y >= by && y <= by + bh) {
      const btnName = typeof btn.name === 'string' ? btn.name : null;
      if (!btnName) continue;
      for (const cmd of scene.commands) {
        if ((cmd.fonction === 'click' || cmd.fonction === 'ifClick') && cmd.target === btnName) {
          applyAction(String(cmd.action ?? ''), null, scene);
          return true;
        }
      }
    }
  }
  return false;
}
