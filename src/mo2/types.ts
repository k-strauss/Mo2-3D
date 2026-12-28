export type RGB = [number, number, number];

export type Mo2Value = string | number | boolean | Mo2Value[];

export type Mo2Family = 'plane' | 'solide' | 'particule' | 'jeu' | 'liste' | 'particle_action' | 'controle';

export class ErreurMo2D extends Error {
  public readonly ligne: number;
  public readonly explication: string;
  public readonly conseil: string;

  constructor(ligne: number, explication: string, conseil = 'corrige cette instruction avant de relancer') {
    super(`Erreur ligne ${ligne} : ${explication}`);
    this.name = 'ErreurMo2D';
    this.ligne = ligne;
    this.explication = explication;
    this.conseil = conseil;
  }
}

export interface Particle {
  px: number;
  py: number;
  pz: number;
  vx: number;
  vy: number;
  vz: number;
  age: number;
  life: number;
  size: number;
}

export interface Mo2Object {
  _id: string;
  _ligne?: number;
  _procedes_bruts?: Record<string, Mo2Value>;
  fonction: string;
  famille: 'plane' | 'solide' | 'particule';
  name: string | null;
  px: number;
  py: number;
  pz: number;
  x: number;
  y: number;
  z: number;
  couleur: RGB;
  border: RGB;
  borderSize: number;
  opacity: number;
  rotation: number;
  rotationX: number;
  rotationY: number;
  rotationZ: number;
  visible: boolean;
  layer: number;
  shadow: boolean;
  round: number;
  fill: boolean;
  light: boolean;
  wireframe: boolean;
  detruit?: boolean;
  count?: number;
  size?: number;
  speed?: number;
  direction?: string | number;
  life?: number;
  gravity?: number;
  spread?: number;
  loop?: boolean;
  attach?: string;
  endColor?: RGB;
  endSize?: number;
  endOpacity?: number;
  particles?: Particle[];
  _started?: boolean;
  _next_emit?: number;
  vx?: number;
  vy?: number;
  vz?: number;
  vitesse_saut?: number | null;
  jump_power?: number;
  sol_y?: number;
}

export interface Mo2Command {
  _id: string;
  _ligne?: number;
  _procedes_bruts?: Record<string, Mo2Value>;
  fonction: string;
  famille: 'jeu' | 'controle';
  [key: string]: unknown;
}

export interface AstBranch {
  condition: string | null;
  corps: AstNode[];
  ligne: number;
}

export type AstNode =
  | { type: 'instruction'; texte: string; ligne: number }
  | { type: 'show'; texte: string; ligne: number }
  | { type: 'call'; nom: string; ligne: number }
  | { type: 'return'; expression: string | null; ligne: number }
  | { type: 'break'; ligne: number }
  | { type: 'continue'; ligne: number }
  | { type: 'function_def'; nom: string; corps: AstNode[]; ligne: number }
  | { type: 'if'; branches: AstBranch[]; ligne: number }
  | { type: 'while' | 'for' | 'repeat' | 'every'; procedes: Record<string, string>; corps: AstNode[]; ligne: number };

export interface FunctionDef {
  corps: AstNode[];
  ligne: number;
}

export interface ConsoleEntry {
  id: number;
  kind: 'log' | 'error' | 'warn' | 'info';
  text: string;
  line?: number;
  timestamp: string;
}

export interface RuntimeState {
  demarre: boolean;
  restart: boolean;
  quitter: boolean;
  fin: 'win' | 'gameover' | null;
  declenche: Record<string, boolean>;
  frame: number;
  elapsedSeconds: number;
  width: number;
  height: number;
  fps: number;
  title: string;
}

export interface Mo2SceneState {
  objects: Mo2Object[];
  commands: Mo2Command[];
  controls: Mo2Command[];
  memory: Record<string, Mo2Value>;
  functions: Record<string, FunctionDef>;
  names: Record<string, number>;
  state: RuntimeState;
}

export type BytecodeOp =
  | { op: 'BRANCH'; line: number; branches: Array<{ condition: string | null; line: number; code: BytecodeOp[] }> }
  | { op: 'WHILE' | 'FOR' | 'REPEAT' | 'EVERY'; line: number; properties: Record<string, string>; code: BytecodeOp[] }
  | { op: 'INSTRUCTION'; line: number; source: string }
  | { op: 'SHOW'; line: number; source: string }
  | { op: 'CALL'; line: number; name: string }
  | { op: 'RETURN'; line: number; expression: string | null }
  | { op: 'BREAK' | 'CONTINUE'; line: number };

export interface BytecodeArtifact {
  format: 'mo2-3d-bytecode';
  bytecode_version: 1;
  language_version: 'V2';
  source_name: string;
  source_sha256: string;
  functions: Array<{ op: 'FUNCTION'; line: number; name: string; code: BytecodeOp[] }>;
  code: BytecodeOp[];
  source: string;
  stats: {
    functions: number;
    instructions: number;
    lines: number;
  };
}

export interface PresetScript {
  id: string;
  filename: string;
  label: string;
  description: string;
  code: string;
}
