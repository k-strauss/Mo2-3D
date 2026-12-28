import React, { useEffect, useMemo, useRef, useState } from 'react';
import {
  AlertTriangle,
  Bug,
  CheckCircle2,
  Code2,
  Eye,
  FileWarning,
  Info,
  Play,
  RotateCcw,
  ShieldAlert,
  Square,
  Terminal,
  Wrench,
} from 'lucide-react';
import { AUDIT_FINDINGS, REPO_STATS, type Severity } from './auditData';
import { PRESET_SCRIPTS } from './mo2/constants';
import { renderScene } from './mo2/renderer';
import { buildSceneFromSource, handleSceneClick, stepScene } from './mo2/runtime';
import { ErreurMo2D, type Mo2SceneState } from './mo2/types';
import gameWindowImg from './assets/images/mo2_game_window_1798443366961.jpg';
import visualEditorImg from './assets/images/mo2_visual_editor_1798443368211.jpg';
import shapesShowcaseImg from './assets/images/mo2_shapes_showcase_1798443367833.jpg';

type TabId = 'apercu' | 'rapport' | 'live';

const SEVERITY_META: Record<
  Severity,
  { label: string; badge: string; border: string; icon: React.ReactNode }
> = {
  critique: {
    label: 'Critique',
    badge: 'bg-rose-500/15 text-rose-300 border-rose-500/40',
    border: 'border-l-rose-500',
    icon: <ShieldAlert className="h-4 w-4 text-rose-400" />,
  },
  elevee: {
    label: 'Élevée',
    badge: 'bg-amber-500/15 text-amber-300 border-amber-500/40',
    border: 'border-l-amber-500',
    icon: <AlertTriangle className="h-4 w-4 text-amber-400" />,
  },
  moyenne: {
    label: 'Moyenne',
    badge: 'bg-sky-500/15 text-sky-300 border-sky-500/40',
    border: 'border-l-sky-500',
    icon: <FileWarning className="h-4 w-4 text-sky-400" />,
  },
  info: {
    label: 'Info',
    badge: 'bg-slate-500/15 text-slate-300 border-slate-500/40',
    border: 'border-l-slate-500',
    icon: <Info className="h-4 w-4 text-slate-400" />,
  },
};

export default function App() {
  const [tab, setTab] = useState<TabId>('apercu');
  const [severityFilter, setSeverityFilter] = useState<'all' | Severity>('all');
  const [areaFilter, setAreaFilter] = useState<string>('all');

  // Interactive simulator state
  const [presetId, setPresetId] = useState<string>('mon_jeu');
  const [code, setCode] = useState<string>(PRESET_SCRIPTS[0].code);
  const [running, setRunning] = useState<boolean>(true);
  const [logs, setLogs] = useState<string[]>([]);
  const [runtimeError, setRuntimeError] = useState<string | null>(null);
  const [runKey, setRunKey] = useState<number>(0);

  const canvasRef = useRef<HTMLCanvasElement | null>(null);
  const sceneRef = useRef<Mo2SceneState | null>(null);
  const keysRef = useRef<Set<string>>(new Set());
  const mouseRef = useRef<{ x: number; y: number }>({ x: 400, y: 300 });

  const filteredFindings = useMemo(() => {
    return AUDIT_FINDINGS.filter((f) => {
      if (severityFilter !== 'all' && f.severity !== severityFilter) return false;
      if (areaFilter !== 'all' && f.area !== areaFilter) return false;
      return true;
    });
  }, [severityFilter, areaFilter]);

  const areas = useMemo(
    () => Array.from(new Set(AUDIT_FINDINGS.map((f) => f.area))),
    []
  );

  // Build & run live Mo2-3D preview
  useEffect(() => {
    if (tab !== 'live') return;
    const collected: string[] = [];
    setRuntimeError(null);
    try {
      const scene = buildSceneFromSource(code, {
        onLog: (t) => collected.push(`[show] ${t}`),
        onWarn: (t) => collected.push(`[warn] ${t}`),
      });
      sceneRef.current = scene;
      setLogs(collected.slice(-50));
    } catch (err) {
      sceneRef.current = null;
      const msg =
        err instanceof ErreurMo2D
          ? `${err.message}\n${err.conseil}`
          : err instanceof Error
          ? err.message
          : String(err);
      setRuntimeError(msg);
      setLogs([`[erreur] ${msg}`]);
    }
  }, [code, tab, runKey]);

  useEffect(() => {
    if (tab !== 'live') return;
    let rafId = 0;
    let last = performance.now();

    const loop = (now: number) => {
      const dt = Math.min(0.05, (now - last) / 1000);
      last = now;
      const scene = sceneRef.current;
      const canvas = canvasRef.current;
      if (scene && canvas) {
        if (running) {
          try {
            stepScene(scene, keysRef.current, mouseRef.current, dt);
            if (scene.state.restart) {
              setRunKey((k) => k + 1);
            }
          } catch (err) {
            setRunning(false);
            setRuntimeError(err instanceof Error ? err.message : String(err));
          }
        }
        const ctx = canvas.getContext('2d');
        if (ctx) {
          if (canvas.width !== scene.state.width || canvas.height !== scene.state.height) {
            canvas.width = scene.state.width;
            canvas.height = scene.state.height;
          }
          renderScene(ctx, scene);
        }
      }
      rafId = requestAnimationFrame(loop);
    };

    rafId = requestAnimationFrame(loop);
    return () => cancelAnimationFrame(rafId);
  }, [tab, running, runKey]);

  useEffect(() => {
    if (tab !== 'live') return;
    const onDown = (e: KeyboardEvent) => {
      const tag = (e.target as HTMLElement | null)?.tagName;
      if (tag === 'TEXTAREA' || tag === 'INPUT') return;
      if (['ArrowUp', 'ArrowDown', 'ArrowLeft', 'ArrowRight', ' '].includes(e.key)) {
        e.preventDefault();
      }
      keysRef.current.add(e.key);
    };
    const onUp = (e: KeyboardEvent) => {
      keysRef.current.delete(e.key);
    };
    window.addEventListener('keydown', onDown);
    window.addEventListener('keyup', onUp);
    return () => {
      window.removeEventListener('keydown', onDown);
      window.removeEventListener('keyup', onUp);
    };
  }, [tab]);

  const counts = useMemo(() => {
    return {
      critique: AUDIT_FINDINGS.filter((f) => f.severity === 'critique').length,
      elevee: AUDIT_FINDINGS.filter((f) => f.severity === 'elevee').length,
      moyenne: AUDIT_FINDINGS.filter((f) => f.severity === 'moyenne').length,
      info: AUDIT_FINDINGS.filter((f) => f.severity === 'info').length,
    };
  }, []);

  return (
    <div className="min-h-screen bg-slate-950 text-slate-100 flex flex-col">
      {/* Header */}
      <header className="border-b border-slate-800 bg-slate-900/90 backdrop-blur sticky top-0 z-20">
        <div className="max-w-7xl mx-auto px-4 sm:px-6 h-14 flex items-center justify-between gap-4">
          <div className="flex items-center gap-3">
            <div className="w-8 h-8 rounded-lg bg-gradient-to-br from-blue-500 to-cyan-400 flex items-center justify-center font-black text-slate-950 text-sm">
              M2
            </div>
            <div>
              <h1 className="text-sm sm:text-base font-bold leading-tight">
                Mo2-3D — Rapport d&apos;audit complet (A à Z)
              </h1>
              <p className="text-[11px] text-slate-400 leading-tight">
                Dépôt k-strauss/Mo2-3D · Python 3.11 + C++20 (g++ 12.2) + C# + CI/CD
              </p>
            </div>
          </div>

          <nav className="flex items-center gap-1 bg-slate-950/70 p-1 rounded-lg border border-slate-800">
            <button
              onClick={() => setTab('apercu')}
              className={`px-3 py-1.5 rounded-md text-xs font-medium flex items-center gap-1.5 transition cursor-pointer ${
                tab === 'apercu'
                  ? 'bg-blue-600 text-white'
                  : 'text-slate-300 hover:bg-slate-800'
              }`}
            >
              <Eye className="h-3.5 w-3.5" />
              Aperçu visuel
            </button>
            <button
              onClick={() => setTab('rapport')}
              className={`px-3 py-1.5 rounded-md text-xs font-medium flex items-center gap-1.5 transition cursor-pointer ${
                tab === 'rapport'
                  ? 'bg-blue-600 text-white'
                  : 'text-slate-300 hover:bg-slate-800'
              }`}
            >
              <Bug className="h-3.5 w-3.5" />
              Erreurs ({AUDIT_FINDINGS.length})
            </button>
            <button
              onClick={() => setTab('live')}
              className={`px-3 py-1.5 rounded-md text-xs font-medium flex items-center gap-1.5 transition cursor-pointer ${
                tab === 'live'
                  ? 'bg-blue-600 text-white'
                  : 'text-slate-300 hover:bg-slate-800'
              }`}
            >
              <Code2 className="h-3.5 w-3.5" />
              Démo live
            </button>
          </nav>
        </div>
      </header>

      <main className="flex-1 max-w-7xl w-full mx-auto px-4 sm:px-6 py-6 space-y-6">
        {/* Global KPI Strip */}
        <section className="grid grid-cols-2 md:grid-cols-4 gap-3">
          <div className="bg-slate-900 border border-slate-800 rounded-xl p-4">
            <div className="text-xs text-slate-400">Tests Python (unittest)</div>
            <div className="mt-1 text-2xl font-bold text-emerald-400">
              {REPO_STATS.pyTestsPassed}/{REPO_STATS.pyTestsTotal}
            </div>
            <div className="text-[11px] text-slate-400 mt-1">
              {REPO_STATS.pyTestsErrored} err (pygame), {REPO_STATS.pyTestsSkipped} skip (PySide6)
            </div>
          </div>

          <div className="bg-slate-900 border border-slate-800 rounded-xl p-4">
            <div className="text-xs text-slate-400">Tests C++20 natifs</div>
            <div className="mt-1 text-2xl font-bold text-rose-400">
              {REPO_STATS.cppTestsPassed}/{REPO_STATS.cppTestsTotal}
            </div>
            <div className="text-[11px] text-slate-400 mt-1">
              {REPO_STATS.cppTestsFailed} échecs (dont 1 SEGFAULT)
            </div>
          </div>

          <div className="bg-slate-900 border border-slate-800 rounded-xl p-4">
            <div className="text-xs text-slate-400">Compilation C++20</div>
            <div className="mt-1 text-2xl font-bold text-amber-400">
              {REPO_STATS.cppSources - 1}/{REPO_STATS.cppSources - 1}
            </div>
            <div className="text-[11px] text-slate-400 mt-1">
              0 échec, {REPO_STATS.cppFilesWithWarnings} fichiers avec warnings
            </div>
          </div>

          <div className="bg-slate-900 border border-slate-800 rounded-xl p-4">
            <div className="text-xs text-slate-400">Anomalies détectées</div>
            <div className="mt-1 text-2xl font-bold text-slate-100">
              {AUDIT_FINDINGS.length}
            </div>
            <div className="text-[11px] text-slate-400 mt-1">
              {counts.critique} critiques · {counts.elevee} élevées · {counts.moyenne} moy.
            </div>
          </div>
        </section>

        {tab === 'apercu' && (
          <div className="space-y-6">
            <div className="bg-slate-900 border border-slate-800 rounded-xl p-5">
              <h2 className="text-lg font-bold mb-1">À quoi ressemble Mo2-3D ?</h2>
              <p className="text-sm text-slate-400 mb-5">
                Illustrations générées à partir du code réel du dépôt (<code className="text-sky-300">mon_jeu.txt</code>,{' '}
                <code className="text-sky-300">mo2_editor.py</code> et les 3 familles dans{' '}
                <code className="text-sky-300">interpreteur.py</code>). Cliquez sur « Démo live » pour exécuter le code en temps réel dans le navigateur.
              </p>

              <div className="grid lg:grid-cols-2 gap-5">
                <figure className="bg-slate-950 border border-slate-800 rounded-xl overflow-hidden">
                  <img
                    src={gameWindowImg}
                    alt="Aperçu de la fenêtre Pygame exécutant mon_jeu.txt"
                    referrerPolicy="no-referrer"
                    className="w-full h-64 object-cover"
                  />
                  <figcaption className="p-4">
                    <div className="font-semibold text-sm">1. Fenêtre de jeu (interpreteur.py + mon_jeu.txt)</div>
                    <p className="text-xs text-slate-400 mt-1">
                      Rendu Pygame 800×600 : fond bleu, textes dynamiques (« Bonjour Kayron », « Score : 0 »), joueur capsule 3D rouge, plateforme verte, étoiles jaunes et émetteurs feu/fumée.
                    </p>
                  </figcaption>
                </figure>

                <figure className="bg-slate-950 border border-slate-800 rounded-xl overflow-hidden">
                  <img
                    src={visualEditorImg}
                    alt="Aperçu de l'éditeur visuel PySide6/Qt mo2_editor.py"
                    referrerPolicy="no-referrer"
                    className="w-full h-64 object-cover"
                  />
                  <figcaption className="p-4">
                    <div className="font-semibold text-sm">2. Éditeur visuel intégré (mo2_editor.py — PySide6/Qt)</div>
                    <p className="text-xs text-slate-400 mt-1">
                      Interface inspirée de Unity : Hiérarchie à gauche, viewport 2D/3D avec grille et gizmos (Q/W/E/R) au centre, Inspecteur à droite et panneaux Projet / Console en bas.
                    </p>
                  </figcaption>
                </figure>

                <figure className="lg:col-span-2 bg-slate-950 border border-slate-800 rounded-xl overflow-hidden">
                  <img
                    src={shapesShowcaseImg}
                    alt="Catalogue des 3 familles Mo2-3D : formes 2D, solides 3D et particules"
                    referrerPolicy="no-referrer"
                    className="w-full h-80 object-cover"
                  />
                  <figcaption className="p-4">
                    <div className="font-semibold text-sm">3. Les 3 familles du langage Mo2-3D V1.0.4</div>
                    <p className="text-xs text-slate-400 mt-1">
                      <strong>Famille 1</strong> : 16 figures planes 2D (square, rectangle, circle, oval, triangle, star, heart, arrow…) ·{' '}
                      <strong>Famille 2</strong> : 16 solides en fausse 3D (cube, sphere, pyramid, cylinder, cone, capsule, torus…) ·{' '}
                      <strong>Famille 3</strong> : 10 émetteurs de particules (fire, smoke, explosion, spark, magic, rain, snow, dust, water, energy).
                    </p>
                  </figcaption>
                </figure>
              </div>
            </div>

            <div className="bg-slate-900 border border-slate-800 rounded-xl p-5">
              <h3 className="text-base font-bold mb-3">Inventaire du dépôt</h3>
              <div className="grid grid-cols-2 sm:grid-cols-3 lg:grid-cols-6 gap-3 text-center text-sm">
                {[
                  ['Python (.py)', REPO_STATS.pyFiles],
                  ['C++ / ObjC++', REPO_STATS.cppSources],
                  ['Headers (.hpp/.h)', REPO_STATS.cppHeaders],
                  ['Tests C++20', REPO_STATS.cppTestsTotal],
                  ['Workflows CI', REPO_STATS.workflows],
                  ['Docs (.md)', REPO_STATS.docs],
                ].map(([label, val]) => (
                  <div key={String(label)} className="bg-slate-950 border border-slate-800 rounded-lg p-3">
                    <div className="text-xl font-bold text-sky-400">{val}</div>
                    <div className="text-xs text-slate-400 mt-0.5">{label}</div>
                  </div>
                ))}
              </div>
            </div>
          </div>
        )}

        {tab === 'rapport' && (
          <div className="space-y-4">
            <div className="flex flex-wrap items-center justify-between gap-3 bg-slate-900 border border-slate-800 rounded-xl p-4">
              <div className="flex flex-wrap items-center gap-2">
                <button
                  onClick={() => setSeverityFilter('all')}
                  className={`px-3 py-1 rounded-md text-xs font-medium border cursor-pointer ${
                    severityFilter === 'all'
                      ? 'bg-slate-100 text-slate-950 border-slate-100'
                      : 'bg-slate-950 text-slate-300 border-slate-700'
                  }`}
                >
                  Toutes ({AUDIT_FINDINGS.length})
                </button>
                {(['critique', 'elevee', 'moyenne', 'info'] as Severity[]).map((sev) => (
                  <button
                    key={sev}
                    onClick={() => setSeverityFilter(sev)}
                    className={`px-3 py-1 rounded-md text-xs font-medium border cursor-pointer ${
                      severityFilter === sev
                        ? SEVERITY_META[sev].badge
                        : 'bg-slate-950 text-slate-400 border-slate-700'
                    }`}
                  >
                    {SEVERITY_META[sev].label} ({counts[sev]})
                  </button>
                ))}
              </div>

              <select
                value={areaFilter}
                onChange={(e) => setAreaFilter(e.target.value)}
                className="bg-slate-950 border border-slate-700 rounded-md px-3 py-1.5 text-xs text-slate-200"
              >
                <option value="all">Tous les modules</option>
                {areas.map((a) => (
                  <option key={a} value={a}>
                    {a}
                  </option>
                ))}
              </select>
            </div>

            <div className="space-y-3">
              {filteredFindings.map((item) => {
                const meta = SEVERITY_META[item.severity];
                return (
                  <article
                    key={item.id}
                    className={`bg-slate-900 border border-slate-800 border-l-4 ${meta.border} rounded-xl p-4 space-y-2`}
                  >
                    <div className="flex flex-wrap items-center justify-between gap-2">
                      <div className="flex items-center gap-2">
                        {meta.icon}
                        <span className="font-mono text-xs text-slate-400">{item.id}</span>
                        <h3 className="font-semibold text-sm text-slate-100">{item.title}</h3>
                      </div>
                      <div className="flex items-center gap-2">
                        <span className="text-[11px] font-mono bg-slate-950 border border-slate-800 px-2 py-0.5 rounded text-sky-300">
                          {item.area}
                        </span>
                        <span className={`text-[11px] border px-2 py-0.5 rounded ${meta.badge}`}>
                          {meta.label}
                        </span>
                      </div>
                    </div>

                    <div className="text-xs font-mono text-slate-400">{item.file}</div>
                    <p className="text-sm text-slate-300 whitespace-pre-line">{item.detail}</p>

                    <div className="grid md:grid-cols-2 gap-3 pt-1 text-xs">
                      <div className="bg-slate-950 border border-slate-800 rounded-lg p-2.5">
                        <div className="text-slate-400 flex items-center gap-1.5 mb-1 font-medium">
                          <Terminal className="h-3.5 w-3.5" /> Preuve vérifiée
                        </div>
                        <div className="font-mono text-slate-200">{item.evidence}</div>
                      </div>
                      <div className="bg-slate-950 border border-slate-800 rounded-lg p-2.5">
                        <div className="text-emerald-400 flex items-center gap-1.5 mb-1 font-medium">
                          <Wrench className="h-3.5 w-3.5" /> Correction recommandée
                        </div>
                        <div className="text-slate-200">{item.fix}</div>
                      </div>
                    </div>
                  </article>
                );
              })}
            </div>
          </div>
        )}

        {tab === 'live' && (
          <div className="grid lg:grid-cols-12 gap-5">
            <div className="lg:col-span-5 flex flex-col gap-3">
              <div className="flex flex-wrap items-center gap-2">
                <select
                  value={presetId}
                  onChange={(e) => {
                    const p = PRESET_SCRIPTS.find((x) => x.id === e.target.value);
                    if (p) {
                      setPresetId(p.id);
                      setCode(p.code);
                      setRunKey((k) => k + 1);
                      setRunning(true);
                    }
                  }}
                  className="bg-slate-900 border border-slate-700 rounded-md px-3 py-1.5 text-xs text-slate-100 flex-1"
                >
                  {PRESET_SCRIPTS.map((p) => (
                    <option key={p.id} value={p.id}>
                      {p.label}
                    </option>
                  ))}
                </select>
                <button
                  onClick={() => setRunning((r) => !r)}
                  className="px-3 py-1.5 rounded-md bg-blue-600 hover:bg-blue-500 text-white text-xs font-medium flex items-center gap-1 cursor-pointer"
                >
                  {running ? <Square className="h-3.5 w-3.5" /> : <Play className="h-3.5 w-3.5" />}
                  {running ? 'Pause' : 'Jouer'}
                </button>
                <button
                  onClick={() => {
                    setRunKey((k) => k + 1);
                    setRunning(true);
                  }}
                  className="px-3 py-1.5 rounded-md bg-slate-800 hover:bg-slate-700 text-slate-100 text-xs font-medium flex items-center gap-1 cursor-pointer"
                >
                  <RotateCcw className="h-3.5 w-3.5" /> Relancer
                </button>
              </div>

              <textarea
                value={code}
                onChange={(e) => setCode(e.target.value)}
                spellCheck={false}
                className="w-full h-96 bg-slate-900 border border-slate-800 rounded-xl p-3 font-mono text-xs text-slate-100 leading-relaxed focus:outline-none focus:border-blue-500"
              />

              {runtimeError && (
                <div className="bg-rose-950/60 border border-rose-500/50 text-rose-200 rounded-xl p-3 text-xs font-mono whitespace-pre-line">
                  {runtimeError}
                </div>
              )}

              <div className="bg-slate-900 border border-slate-800 rounded-xl p-3">
                <div className="text-[11px] font-semibold text-slate-400 mb-1.5 flex items-center gap-1.5">
                  <Terminal className="h-3.5 w-3.5" /> Console Mo2-3D
                </div>
                <div className="font-mono text-[11px] space-y-0.5 max-h-28 overflow-y-auto text-slate-300">
                  {logs.length === 0 ? (
                    <span className="text-slate-500">Aucune sortie.</span>
                  ) : (
                    logs.map((l, i) => <div key={i}>{l}</div>)
                  )}
                </div>
              </div>
            </div>

            <div className="lg:col-span-7 flex flex-col gap-3">
              <div className="bg-slate-900 border border-slate-800 rounded-xl p-3 flex flex-col items-center">
                <canvas
                  ref={canvasRef}
                  width={800}
                  height={600}
                  onMouseMove={(e) => {
                    const rect = e.currentTarget.getBoundingClientRect();
                    mouseRef.current = {
                      x: ((e.clientX - rect.left) / rect.width) * e.currentTarget.width,
                      y: ((e.clientY - rect.top) / rect.height) * e.currentTarget.height,
                    };
                  }}
                  onClick={(e) => {
                    const scene = sceneRef.current;
                    if (!scene) return;
                    const rect = e.currentTarget.getBoundingClientRect();
                    const x = ((e.clientX - rect.left) / rect.width) * e.currentTarget.width;
                    const y = ((e.clientY - rect.top) / rect.height) * e.currentTarget.height;
                    handleSceneClick(scene, x, y);
                  }}
                  className="w-full max-w-[800px] aspect-[4/3] rounded-lg border border-slate-700 bg-slate-950"
                />
                <div className="mt-2.5 flex items-center gap-2 text-xs text-slate-400">
                  <CheckCircle2 className="h-3.5 w-3.5 text-emerald-400" />
                  Rendu HTML5 Canvas en direct · Flèches directionnelles &amp; Espace pour jouer
                </div>
              </div>
            </div>
          </div>
        )}
      </main>
    </div>
  );
}
