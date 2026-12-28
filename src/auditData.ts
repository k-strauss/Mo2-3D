export type Severity = 'critique' | 'elevee' | 'moyenne' | 'info';

export interface AuditFinding {
  id: string;
  severity: Severity;
  area: 'C++20' | 'Python' | 'CMake' | 'CI/CD' | 'Sécurité' | 'Docs & Versions';
  file: string;
  title: string;
  detail: string;
  evidence: string;
  fix: string;
}

export const REPO_STATS = {
  pyFiles: 46,
  pySyntaxErrors: 0,
  pyTestsTotal: 112,
  pyTestsPassed: 97,
  pyTestsErrored: 9,
  pyTestsSkipped: 6,
  cppSources: 62,
  cppHeaders: 72,
  cppCompileFails: 0,
  cppFilesWithWarnings: 9,
  cppTestsTotal: 44,
  cppTestsPassed: 37,
  cppTestsFailed: 7,
  csFiles: 3,
  workflows: 11,
  docs: 102,
};

export const AUDIT_FINDINGS: AuditFinding[] = [
  {
    id: 'CPP-01',
    severity: 'critique',
    area: 'C++20',
    file: 'native/src/physics_backend.cpp:84',
    title: 'SEGFAULT — Référence pendante sur un std::vector temporaire',
    detail:
      'PhysicsWorld::step() retourne std::vector<PhysicsContact> par valeur, mais BuiltinPhysicsBackend::step() retourne const std::vector<PhysicsContact>& directement vers ce temporaire détruit immédiatement.',
    evidence: 'g++ -Wreturn-local-addr + physics_backend_tests → SIGSEGV (code 139).',
    fix: 'Stocker le résultat dans un membre std::vector<PhysicsContact> contacts_ ou retourner par valeur dans PhysicsBackend.',
  },
  {
    id: 'PY-01',
    severity: 'critique',
    area: 'Python',
    file: 'interpreteur.py:164 & 684',
    title: "EXEMPLE intégré à interpreteur.py ne démarre pas",
    detail:
      "La constante EXEMPLE (aussi écrite si mon_jeu.txt est absent) contient spawn : target=etoile1, px=random, py=random, time=60; mais la ligne 684 essaie de convertir px/py en int pour toutes les commandes.",
    evidence: "lire_fichier() et compile_source() échouent : ErreurMo2D: valeur numerique invalide pour px.",
    fix: 'Exempter px="random" / py="random" / pz="random" de la conversion numérique pour la commande spawn.',
  },
  {
    id: 'CPP-02',
    severity: 'elevee',
    area: 'C++20',
    file: 'native/src/ast.cpp & name_resolver.cpp:25-32',
    title: 'Compilateur C++ cassé : NameResolver rejette toute affectation',
    detail:
      "AstBuilder range le nom et l'opérateur << d'une façon différente de celle attendue par NameResolver::visit() (t[1]->value != \"<<\"), ce qui bloque la résolution de noms.",
    evidence: 'name_resolver_tests → ABORT (code 134) : N0001 malformed variable assignment (L1, L3, L5) + N0004.',
    fix: "Aligner le format de VariableAssignment entre AstBuilder, NameResolver et IrBuilder.",
  },
  {
    id: 'CPP-03',
    severity: 'elevee',
    area: 'C++20',
    file: 'native/src/ir.cpp:145',
    title: 'Compilateur C++ cassé : IrBuilder échoue sur toutes les affectations',
    detail:
      "Même incompatibilité avec AstBuilder : toute instruction nom << valeur; produit I0001 malformed variable assignment cannot be lowered. Aussi -Wmissing-field-initializers sur Lowerer{diagnostics}.",
    evidence: 'ir_tests → ABORT (code 134) : I0001 L1, L2, L5, L8.',
    fix: "Lire la structure réelle produite par AstBuilder lors de l'abaissement en IR et initialiser tous les champs.",
  },
  {
    id: 'CPP-04',
    severity: 'elevee',
    area: 'C++20',
    file: 'native/src/parser.cpp:54',
    title: "Parser C++ rejette '} else {' (sans ':')",
    detail:
      "Le parseur exige has_colon == true avant tout '{', donc un bloc else { valide déclenche une erreur bloquante P0003.",
    evidence: 'parser_tests → ABORT (code 134) : P0003 L4 a block must follow a control or function declaration.',
    fix: "Autoriser explicitement les blocs 'else {' sans deux-points dans SyntaxParser::parse_statement().",
  },
  {
    id: 'PY-02',
    severity: 'elevee',
    area: 'Python',
    file: 'interpreteur.py:1280-1286',
    title: 'La boucle for efface toutes les variables modifiées dedans',
    detail:
      'base = dict(memoire) puis memoire.clear(); memoire.update(base) restaure toute la mémoire globale au lieu de restaurer seulement la variable de boucle ($i).',
    evidence: 'Test total << 0; for (0..4) { total << $total + $i; } → affiche total = 0 au lieu de 6.',
    fix: 'Sauvegarder et restaurer uniquement memoire[variable] (ou supprimer si elle n’existait pas avant).',
  },
  {
    id: 'CMAKE-01',
    severity: 'elevee',
    area: 'CMake',
    file: 'native/CMakeLists.txt:819-852',
    title: 'Test mo2_advanced_physics_animation_tests imbriqué dans else() de if(APPLE)',
    detail:
      "Ce test n'est jamais compilé sur macOS, et sur Linux/Windows il est toujours ajouté même avec -DMO2_BUILD_NATIVE_TESTS=OFF.",
    evidence: 'Lecture directe de native/CMakeLists.txt lignes 828–852.',
    fix: 'Déplacer la cible dans le bloc if(MO2_BUILD_NATIVE_TESTS) hors du if(APPLE).',
  },
  {
    id: 'CPP-05',
    severity: 'moyenne',
    area: 'C++20',
    file: 'native/src/joints.cpp:73-92',
    title: 'Formule du joint Spring incohérente avec son test unitaire',
    detail:
      'Avec rest_length=1, stiffness=0.5, a=0, b=3, inv_a=inv_b=1 : correction=0.5 et amount=0.5, mais a avance de +0.5 ET b recule de -0.5, donc distance(a,b)=2.0 au lieu de 2.5 attendu.',
    evidence: 'joints_tests:54 → ABORT (code 134) : Assertion solved.solved && near(distance(a,b),2.5F) failed.',
    fix: 'Vérifier la convention attendue (correction appliquée une fois vs par corps) et aligner le solver ou le test.',
  },
  {
    id: 'CPP-06',
    severity: 'moyenne',
    area: 'C++20',
    file: 'native/src/perception.cpp:82',
    title: "Mémoire IA : condition '>' stricte au lieu de '>='",
    detail:
      'Après exactement 2.0 s sans voir la cible (memory_duration = 2.0), elle reste mémorisée car time_since_seen > settings.memory_duration est faux.',
    evidence: 'perception_tests:49 → ABORT (code 134) : Assertion perception.find(2) == nullptr failed.',
    fix: 'Utiliser >= (avec une petite tolérance flottante si nécessaire) pour oublier les cibles expirées.',
  },
  {
    id: 'CPP-07',
    severity: 'moyenne',
    area: 'C++20',
    file: 'native/src/vehicle_cloth.cpp:44-47',
    title: 'Test véhicule échoue : le freinage ramène la vitesse à 0 en 1 frame',
    detail:
      "Après 1 frame d'accélération, 1 frame de freinage à 100% dépasse la vitesse courante, ce qui clampe forward_speed = 0.0F et laisse position inchangée.",
    evidence: 'vehicle_cloth_tests:25 → ABORT (code 134) : Assertion !(vehicle.position==old) failed.',
    fix: 'Intégrer avec la vitesse moyenne (semi-implicite) ou ajuster les paramètres du test de freinage.',
  },
  {
    id: 'PY-03',
    severity: 'moyenne',
    area: 'Python',
    file: 'mo2_engine/compiler.py:28 & interpreteur.py:8',
    title: 'Le compilateur V2 dépend inutilement de pygame',
    detail:
      "compile_source() importe interpreteur, qui exécute import pygame dès le chargement. Sans pygame, compiler du texte en JSON échoue.",
    evidence: '9/9 tests de test_compiler.py échouent en erreur sans pygame (ModuleNotFoundError).',
    fix: "Extraire l'analyseur syntaxique dans un module pur Python sans dépendance pygame.",
  },
  {
    id: 'PY-04',
    severity: 'moyenne',
    area: 'Python',
    file: 'interpreteur.py:424-445',
    title: 'separer_procedes() casse sur les virgules dans les chaînes',
    detail:
      'La séparation par virgule ne tient pas compte des guillemets doubles.',
    evidence: 'text : px=10, py=10, content="Bonjour, monde"; → ErreurMo2D: procede invalide : monde".',
    fix: 'Ignorer les virgules à l’intérieur des chaînes entre guillemets doubles.',
  },
  {
    id: 'PY-05',
    severity: 'moyenne',
    area: 'Python',
    file: 'interpreteur.py:653-656 & 2045',
    title: 'Les textes littéraux gardent leurs guillemets à l’affichage',
    detail:
      'text : px=10, py=10, content="Hello"; stocke littéralement \'"Hello"\' au lieu de \'Hello\'.',
    evidence: 'Test lire_fichier() → content == \'"Hello"\'.',
    fix: 'Retirer les guillemets englobants pour les valeurs texte littérales.',
  },
  {
    id: 'PY-06',
    severity: 'moyenne',
    area: 'Python',
    file: 'interpreteur.py:2480-2484',
    title: 'Action restart incomplète',
    detail:
      "restart remet seulement visible=True, fin=None et score=0. Il ne remet pas detruit=False, ne vide pas declenche, et ne réinitialise ni positions, ni life, ni timer.",
    evidence: 'Relecture de interpreteur.py lignes 2480–2484.',
    fix: 'Conserver un snapshot initial de la scène/mémoire et tout restaurer lors de restart.',
  },
  {
    id: 'SEC-01',
    severity: 'moyenne',
    area: 'Sécurité',
    file: 'interpreteur.py:1096 & 1987',
    title: 'Absence de confinement de chemin sur import et sound/music',
    detail:
      "Contrairement à mo2_engine/hardening.py (qui fournit resolve_safe_path), interpreteur.py utilise directement os.path.join(DOSSIER_JEU_ACTUEL, fichier_import) et autorise '..'.",
    evidence: 'Inspection de interpreteur.py:1096 et jouer_son():1987.',
    fix: 'Réutiliser resolve_safe_path() de mo2_engine/hardening.py dans interpreteur.py.',
  },
  {
    id: 'SEC-02',
    severity: 'moyenne',
    area: 'Sécurité',
    file: 'interpreteur.py:397',
    title: 'Utilisation de eval() dans resoudre_variable_procede()',
    detail:
      "Même filtré par regex [0-9+*/().%\\s-]+ et __builtins__: {}, eval() reste fragile et permet un blocage CPU (ex. exposant géant 9**9**9 via **).",
    evidence: 'interpreteur.py:397 : return eval(expression, {"__builtins__": {}}, {}).',
    fix: "Remplacer eval() par l'évaluateur AST sûr déjà présent dans evaluer_expression_variable().",
  },
  {
    id: 'CI-01',
    severity: 'moyenne',
    area: 'CI/CD',
    file: '.github/workflows/final-validation.yml:6-12',
    title: 'Le workflow final ne se déclenche pas sur les fichiers Python/C#',
    detail:
      "paths: surveille CMakeLists.txt, cmake/**, native/**, tests/** et requirements.txt, mais oublie interpreteur.py, mo2_engine/**, mo2_compiler.py, mo2_editor.py et integrations/**.",
    evidence: 'Lecture de .github/workflows/final-validation.yml lignes 6–12.',
    fix: 'Ajouter tous les chemins de code source dans le filtre paths:.',
  },
  {
    id: 'CMAKE-02',
    severity: 'info',
    area: 'CMake',
    file: 'native/CMakeLists.txt:936-946',
    title: 'mo2_architecture_tests sans -UNDEBUG ni lien NativeCore',
    detail:
      'La cible ne définit pas -UNDEBUG / /UNDEBUG et ne lie pas Mo2::NativeCore (contrairement aux 43 autres tests).',
    evidence: 'Lecture de native/CMakeLists.txt lignes 935–947.',
    fix: 'Factoriser la création des tests dans une fonction CMake mo2_add_test() unique (supprime ~750 lignes dupliquées).',
  },
  {
    id: 'PY-07',
    severity: 'info',
    area: 'Python',
    file: 'interpreteur.py:871-887, 633-699, 2190-2203, 2443',
    title: 'Incohérences mineures du langage Mo2-3D',
    detail:
      '• !f : { return 5; } sur une ligne est refusé avec un mauvais message.\n• action=typo dans ifScore/ifTimer/ifTouch est accepté sans erreur.\n• ifKey ne gère que space/enter/arrows/wasd.\n• animate traite x/y comme destination absolue au lieu de décalage.\n• if : $timer==0 || $life==0 { gameOver; } dans mon_jeu.txt spamme la console 60x/s.\n• Clic sur un bouton visible=false déclenche encore son action.',
    evidence: 'Vérifié par tests directs sur interpreteur.py.',
    fix: 'Valider les actions connues, étendre le mapping clavier et documenter le comportement exact de animate.',
  },
  {
    id: 'CPP-08',
    severity: 'info',
    area: 'C++20',
    file: 'native/src/*.cpp (9 fichiers)',
    title: 'Avertissements GCC -Wall -Wextra -Wpedantic',
    detail:
      '9 fichiers compilent avec avertissements : audio_engine.cpp & debugger_profiler_document.cpp (-Wmisleading-indentation), ir.cpp / model_importer.cpp / name_resolver.cpp / type_checker.cpp (-Wmissing-field-initializers), perception.cpp & vehicle_cloth.cpp (-Wunused-function distance), physics_backend.cpp (-Wreturn-local-addr critique).',
    evidence: 'Compilation complète g++ 12.2 -std=c++20 -Wall -Wextra -Wpedantic.',
    fix: 'Corriger les indentations, champs manquants et supprimer les helpers inutilisés.',
  },
  {
    id: 'DOC-01',
    severity: 'info',
    area: 'Docs & Versions',
    file: 'CMakeLists.txt / version.py / interpreteur.py / README.md',
    title: '4 numéros de version contradictoires dans le dépôt',
    detail:
      'CMakeLists.txt annonce 3.0.0, mo2_engine/version.py annonce 2.0.0-dev, README.md et les en-têtes annoncent V1.0.4, tandis que interpreteur.py:2384 & 2416 affiche encore "Mo2-3D V1.0.3".',
    evidence: 'Comparaison directe des 4 fichiers.',
    fix: 'Centraliser une source unique de version pour le moteur, le langage et le cœur natif.',
  },
];
