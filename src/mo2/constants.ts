import type { PresetScript } from './types';

export const PLANE_FUNCTIONS = [
  'square',
  'rectangle',
  'circle',
  'oval',
  'triangle',
  'diamond',
  'pentagon',
  'hexagon',
  'octagon',
  'trapezoid',
  'parallelogram',
  'star',
  'heart',
  'cross',
  'arrow',
  'line',
] as const;

export const SOLID_FUNCTIONS = [
  'cube',
  'box',
  'sphere',
  'oval3d',
  'pyramid',
  'cylinder',
  'cone',
  'prism',
  'diamond3d',
  'capsule',
  'torus',
  'star3d',
  'heart3d',
  'cross3d',
  'arrow3d',
  'platform',
] as const;

export const PARTICLE_FUNCTIONS = [
  'fire',
  'smoke',
  'explosion',
  'spark',
  'magic',
  'rain',
  'snow',
  'dust',
  'water',
  'energy',
] as const;

export const PARTICLE_COLORS: Record<string, string> = {
  fire: 'orange',
  smoke: 'gray',
  explosion: 'orange',
  spark: 'yellow',
  magic: 'purple',
  rain: 'deepskyblue',
  snow: 'white',
  dust: 'tan',
  water: 'blue',
  energy: 'cyan',
};

export const PLANE_SET = new Set<string>(PLANE_FUNCTIONS);
export const SOLID_SET = new Set<string>(SOLID_FUNCTIONS);
export const PARTICLE_SET = new Set<string>(PARTICLE_FUNCTIONS);
export const SHAPE_SET = new Set<string>([...PLANE_FUNCTIONS, ...SOLID_FUNCTIONS, ...PARTICLE_FUNCTIONS]);

export const WINDOW_COMMANDS = new Set(['window', 'game']);
export const SCENE_COMMANDS = new Set(['background', 'grid']);
export const UI_COMMANDS = new Set(['text', 'button', 'bar']);
export const MOVEMENT_COMMANDS = new Set(['move', 'bounce', 'rotate', 'follow', 'patrol']);
export const CONTROL_COMMANDS = new Set(['player', 'jump', 'click', 'mouse']);
export const PHYSICS_COMMANDS = new Set(['gravity', 'collision', 'solid', 'physics']);
export const CAMERA_COMMANDS = new Set(['camera', 'shake']);
export const LIGHT_COMMANDS = new Set(['light', 'ambient']);
export const SOUND_COMMANDS = new Set(['sound', 'music']);
export const EVENT_COMMANDS = new Set(['ifTouch', 'ifClick', 'ifKey', 'ifScore', 'ifTimer', 'spawn', 'destroy']);
export const ANIMATION_COMMANDS = new Set(['blink', 'pulse', 'fade', 'animate']);

export const GAME_COMMANDS = new Set([
  ...WINDOW_COMMANDS,
  ...SCENE_COMMANDS,
  ...UI_COMMANDS,
  ...MOVEMENT_COMMANDS,
  ...CONTROL_COMMANDS,
  ...PHYSICS_COMMANDS,
  ...CAMERA_COMMANDS,
  ...LIGHT_COMMANDS,
  ...SOUND_COMMANDS,
  ...EVENT_COMMANDS,
  ...ANIMATION_COMMANDS,
]);

export const KNOWN_PROPERTIES = new Set([
  'px', 'py', 'pz', 'x', 'y', 'z', 'taille', 'color', 'border', 'borderSize', 'opacity',
  'rotation', 'rotationX', 'rotationY', 'rotationZ', 'visible', 'layer', 'shadow', 'round',
  'fill', 'light', 'wireframe', 'name', 'title', 'fps', 'fullscreen', 'size', 'content',
  'value', 'max', 'target', 'vx', 'vy', 'vz', 'speed', 'with', 'keys', 'power', 'key', 'gravity',
  'action', 'follow', 'direction', 'bounce', 'friction', 'mass', 'zoom', 'time', 'file',
  'volume', 'loop', 'score', 'life', 'sound', 'seconds', 'condition', 'times', 'count',
  'from', 'to', 'step', 'start', 'end', 'variable', 'spread', 'attach', 'endColor', 'endSize', 'endOpacity',
  'animation', 'frame', 'scale', 'collision', 'collisionType', 'solid',
]);

export const REQUIRED_GAME_PROPS: Record<string, string[]> = {
  window: [],
  game: [],
  background: [],
  grid: [],
  text: ['px', 'py', 'content'],
  button: ['px', 'py', 'x', 'y', 'content'],
  bar: ['px', 'py', 'x', 'y', 'value', 'max'],
  move: ['target'],
  bounce: ['target'],
  rotate: ['target'],
  follow: ['target', 'with'],
  patrol: ['target', 'px', 'py', 'x', 'y'],
  player: ['target'],
  jump: ['target'],
  click: ['target', 'action'],
  mouse: ['target'],
  gravity: ['target'],
  collision: ['target', 'with'],
  solid: ['target'],
  physics: ['target'],
  camera: [],
  shake: [],
  light: ['px', 'py'],
  ambient: [],
  sound: ['file'],
  music: ['file'],
  ifTouch: ['target', 'with'],
  ifClick: ['target', 'action'],
  ifKey: ['key', 'action'],
  ifScore: ['value', 'action'],
  ifTimer: ['value', 'action'],
  spawn: ['target'],
  destroy: ['target'],
  blink: ['target'],
  pulse: ['target'],
  fade: ['target', 'opacity'],
  animate: ['target'],
};

export const ENGINE_VERSION = '2.0.0-dev';
export const LANGUAGE_VERSION = '1.0.4';
export const FOCAL_LENGTH = 400;
export const DEFAULT_WIDTH = 800;
export const DEFAULT_HEIGHT = 600;
export const MAX_LOOP_ITERATIONS = 10000;
export const MAX_CALL_DEPTH = 10000;

export const PRESET_SCRIPTS: PresetScript[] = [
  {
    id: 'mon_jeu',
    filename: 'mon_jeu.txt',
    label: 'mon_jeu.txt (Démo)',
    description: 'Variables, fonctions d’appel, joueur 3D, étoiles, timer et particules',
    code: `///
Mo2-3D V1.0.4 — exemple : fonctions d'appel, retour et score.
///

window : x=800, y=600, title=Mon_Jeu, color=white;
background : color=royalblue;

// Variables globales du jeu
score << 0;
life << 3;
timer << 60;
vitesse << 5;
nomJoueur << "Kayron";
message << "Bonjour " + $nomJoueur;
messageScore << "Score : " + $score;
couleurJoueur << "crimson";
pointsEtoiles << [10];
add : target=pointsEtoiles, value=20;
remove : target=pointsEtoiles, value=20;
points << 10;
positionAleatoire << random(100, 700);

// Variables utilisées par les fonctions
pointsSoin << 10;
nombre << 50;
positionX << 300;
positionY << 280;
nomEtoile << "etoileBonus1";

compteurGlobal << 0;
incrementGlobal << 5;

!ajouterScore : {
    score << $score + $points;
    messageScore << "Score : " + $score;
    show($score)
}

!gameOver : {
    message << "Game Over " + $nomJoueur;
    show($score)
}

!soigner : {
    life << $life + $pointsSoin;
    show($life)
}

!creerEtoile : {
    star : px=$positionX, py=$positionY, x=32, y=32, color=yellow, name=$nomEtoile;
}

!doubler : {
    return $nombre * 2;
}

!maFonctionLibre : {
    compteurGlobal << $compteurGlobal + $incrementGlobal;
}

maFonctionLibre;
incrementGlobal << 10;
maFonctionLibre;
show($compteurGlobal)

soigner;
pointsSoin << 50;
soigner;

resultatDouble << doubler;
show($resultatDouble)

creerEtoile;
positionX << 420;
positionY << 220;
nomEtoile << "etoileBonus2";
creerEtoile;

// Interface et objets du jeu
grid : px=0, py=0, x=800, y=600, size=50, color=#1e3a8a, borderSize=1, visible=true;
text : px=32, py=24, content=$message, color=white, size=28, layer=10, shadow=true;
text : px=32, py=62, content=$messageScore, color=yellow, size=26, layer=10, shadow=true;
bar : px=560, py=28, x=200, y=20, value=$life, max=63, color=lime, border=white, name=barreVie;

capsule : px=140, py=400, pz=50, x=42, y=96, z=42, color=$couleurJoueur, name=joueur1, layer=2;
platform : px=400, py=520, pz=20, x=760, y=26, z=120, color=seagreen, name=sol1, layer=1;
star : px=400, py=350, x=50, y=50, color=gold, name=etoile1, layer=2, shadow=true;
player : target=joueur1, speed=$vitesse, keys=arrows;
jump : target=joueur1, power=12, key=space, gravity=true;
gravity : target=joueur1, power=1.5, direction=down;
collision : target=joueur1, with=sol1;
rotate : target=etoile1, speed=2;
pulse : target=etoile1, size=14, speed=4;

every : seconds=1 {
    timer << $timer - 1;
    show($timer)
}

if : touch(joueur1,etoile1) {
    points << $pointsEtoiles[0];
    ajouterScore;
    message << "Bravo " + $nomJoueur + " !";
    destroy : target=etoile1;
}

if : $timer==0 || $life==0 {
    gameOver;
}

// Famille 3 : Particules
fire : name=feuDemo, px=680, py=470, count=18, color=orange, endColor=red, size=6, life=55, spread=25;
smoke : name=fumeeDemo, px=680, py=445, count=8, color=gray, size=5, speed=1, life=80;
`,
  },
  {
    id: 'vitrine',
    filename: 'vitrine_v104.txt',
    label: 'Vitrine V1.0.4',
    description: 'Toutes les formes 2D, tous les solides 3D et émetteurs de particules',
    code: `// Mo2-3D V1.0.4 — Vitrine des 3 familles (2D, 3D, Particules)
window : x=800, y=600, title=Vitrine_Mo2_3D, color=#1e293b;
background : color=#1e293b;
grid : px=0, py=0, x=800, y=600, size=40, color=#334155, borderSize=1, visible=true;

text : px=20, py=12, content="Famille 1 : 16 Figures Planes (2D)", color=white, size=18;

square : px=24, py=46, x=42, y=42, color=white, name=carre1;
rectangle : px=80, py=46, x=76, y=42, color=red, border=blue, borderSize=3, round=10, name=rect1;
circle : px=170, py=46, x=44, y=44, color=pink, opacity=90, shadow=true, name=cercle1;
oval : px=228, py=46, x=64, y=40, fill=false, border=violet, borderSize=3, name=ovale1;
triangle : px=306, py=46, x=48, y=44, color=lime, rotation=10, name=tri1;
diamond : px=366, py=46, x=44, y=44, color=deepskyblue, name=diam1;
pentagon : px=422, py=46, x=44, y=44, color=orange, name=pent1;
hexagon : px=478, py=46, x=44, y=44, color=yellow, name=hex1;
octagon : px=534, py=46, x=44, y=44, color=purple, name=oct1;
trapezoid : px=590, py=46, x=56, y=44, color=teal, name=trap1;
parallelogram : px=658, py=46, x=56, y=44, color=coral, name=para1;
star : px=726, py=46, x=48, y=48, color=gold, name=etoile1;

heart : px=24, py=112, x=48, y=46, color=red, name=coeur1;
cross : px=88, py=112, x=44, y=44, color=hotpink, name=croix1;
arrow : px=150, py=116, x=74, y=38, color=cyan, name=fleche1;
line : px=244, py=126, x=180, y=16, color=yellow, borderSize=4, name=ligne1;

text : px=20, py=182, content="Famille 2 : Solides 3D en fausse perspective", color=white, size=18;

cube : px=90, py=270, pz=40, x=54, y=54, z=54, color=limegreen, rotationY=35, rotationX=18, light=true, name=cube1;
box : px=185, py=270, pz=60, x=76, y=46, z=56, color=dodgerblue, rotationY=25, name=boite1;
sphere : px=295, py=270, pz=70, x=58, y=58, z=58, color=hotpink, opacity=95, shadow=true, name=sphere1;
oval3d : px=395, py=270, pz=55, x=72, y=46, z=42, color=orange, name=ovale3d1;
pyramid : px=500, py=270, pz=45, x=64, y=64, z=64, wireframe=true, border=cyan, name=pyr1;
cylinder : px=600, py=270, pz=50, x=50, y=72, z=50, color=mediumpurple, name=cyl1;
cone : px=695, py=270, pz=50, x=54, y=72, z=54, color=gold, name=cone1;

prism : px=95, py=395, pz=50, x=58, y=58, z=58, color=springgreen, rotationY=20, name=prisme1;
diamond3d : px=190, py=395, pz=45, x=56, y=68, z=56, color=deepskyblue, name=diam3d1;
capsule : px=285, py=395, pz=40, x=42, y=76, z=42, color=white, name=caps1;
torus : px=385, py=395, pz=45, x=68, y=68, z=26, color=orange, rotationY=25, name=torus1;
star3d : px=490, py=395, pz=45, x=64, y=64, z=20, color=yellow, name=etoile3d1;
heart3d : px=590, py=395, pz=45, x=60, y=60, z=20, color=crimson, name=coeur3d1;
arrow3d : px=695, py=395, pz=45, x=72, y=38, z=20, color=cyan, name=fleche3d1;

rotate : target=cube1, speed=1.2;
rotate : target=pyr1, speed=1.5;
rotate : target=diam3d1, speed=2;
rotate : target=torus1, speed=1.4;
rotate : target=star3d1, speed=1.8;
rotate : target=heart3d1, speed=1.3;
rotate : target=etoile1, speed=1.5;

text : px=20, py=465, content="Famille 3 : Particules", color=white, size=18;
fire : name=feu1, px=110, py=545, count=22, color=orange, endColor=red, size=6, life=50, spread=28;
smoke : name=fumee1, px=240, py=545, count=10, color=lightgray, size=6, speed=1.4, life=75;
magic : name=magie1, px=390, py=545, count=16, color=violet, endColor=cyan, size=5, direction=all, spread=180, life=60;
spark : name=etincelle1, px=540, py=545, count=18, color=yellow, size=4, speed=3.5, spread=60, life=40;
energy : name=energie1, px=685, py=545, count=20, color=cyan, endColor=blue, size=5, direction=up, spread=45, life=55;
`,
  },
  {
    id: 'starter',
    filename: 'mon_jeu_depart.txt',
    label: 'Projet de départ (SDK)',
    description: 'Modèle minimal pour écrire votre premier jeu Mo2-3D',
    code: `// Projet de départ Mo2-3D
window : x=800, y=600, title=Mon_Premier_Jeu, color=white;
game : fps=60, fullscreen=false;

score << 0;
message << "Bienvenue dans Mo2-3D";

background : color=#0f172a, opacity=100, layer=0;
grid : px=0, py=0, x=800, y=600, size=50, color=#1e293b, borderSize=1, visible=true;
square : px=360, py=260, x=80, y=80, color=orange, border=white, round=12, name=joueur, shadow=true;
text : px=28, py=24, content=$message, color=white, size=26;
text : px=28, py=60, content="Utilise les flèches pour déplacer le carré", color=skyblue, size=18;

player : target=joueur, speed=5, keys=arrows;
`,
  },
  {
    id: 'arcade',
    filename: 'mini_jeu_etoiles.txt',
    label: 'Mini-jeu Étoiles',
    description: 'Jeu interactif : attrapez la balle et les étoiles avec les flèches et Espace',
    code: `// Mini-jeu d'arcade Mo2-3D
window : x=800, y=600, title=Chasse_Etoiles, color=#0b1120;
background : color=#0b1120;
grid : px=0, py=0, x=800, y=600, size=50, color=#1e293b, borderSize=1, visible=true;

score << 0;
hud << "Score : " + $score;

// Décor & plateformes
platform : px=400, py=560, pz=0, x=800, y=40, z=80, color=seagreen, name=sol;
rectangle : px=140, py=410, x=180, y=22, color=teal, border=white, round=8, name=plat1;
rectangle : px=480, py=340, x=180, y=22, color=teal, border=white, round=8, name=plat2;
solid : target=sol;
solid : target=plat1;
solid : target=plat2;

// Joueur
square : px=80, py=470, x=44, y=44, color=dodgerblue, border=white, round=8, name=hero, shadow=true;
player : target=hero, speed=5, keys=arrows;
gravity : target=hero, power=4, direction=down;
jump : target=hero, power=14, key=space, gravity=true;

// Balle rebondissante & étoiles
circle : px=400, py=180, x=34, y=34, color=hotpink, border=white, name=balle, shadow=true;
bounce : target=balle, vx=3.5, vy=2.5;
star : px=205, py=350, x=44, y=44, color=gold, border=orange, name=etoile1;
star : px=545, py=280, x=44, y=44, color=gold, border=orange, name=etoile2;
rotate : target=etoile1, speed=2;
rotate : target=etoile2, speed=-2;

magic : name=sparkle1, px=227, py=372, count=10, color=yellow, endColor=orange, size=3, direction=all, spread=180, life=45;
magic : name=sparkle2, px=567, py=302, count=10, color=yellow, endColor=orange, size=3, direction=all, spread=180, life=45;

// Interface
text : px=24, py=20, content=$hud, color=yellow, size=28, shadow=true;
text : px=24, py=56, content="Flèches : bouger  |  Espace : sauter", color=lightgray, size=16;
button : px=650, py=20, x=120, y=36, content=Rejouer, color=mediumseagreen, border=white, round=8, size=18, name=btnReset;
click : target=btnReset, action=restart;

ifTouch : target=hero, with=etoile1, action=destroy, score=10;
ifTouch : target=hero, with=etoile2, action=destroy, score=20;
if : $score >= 0 {
    hud << "Score : " + $score;
}
ifScore : value=30, action=win;
`,
  },
];
