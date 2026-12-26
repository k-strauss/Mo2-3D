# Phase 85 — Interface utilisateur native en jeu

## Ajouts

- Nouveau module `mo2::ui::UiRuntime`, distinct du modèle d'édition `mo2::editor::UiDocument` introduit en phase 77.
- Résolution des éléments visibles dans un viewport redimensionnable, avec conversion des coordonnées du canvas 1920×1080 vers les pixels.
- Calcul des ancres (neuf positions) et application effective des conteneurs Absolute, Horizontal et Vertical.
- Production d'une liste ordonnée de commandes de dessin contenant le type de widget, les limites, la couleur, le texte et l'état activé.
- Détection du survol et du bouton sous le pointeur, capture press/release et émission d'un événement Click seulement si le même bouton activé reçoit les deux actions.
- Propagation de la visibilité et de l'état activé des parents vers leurs enfants ; rejet des viewports invalides.
- Ajout de la cible CTest `mo2_ui_runtime_tests`.

## Limites connues

Ce module prépare les commandes de rendu et les événements, mais ne dessine pas lui-même avec OpenGL/Vulkan/DirectX/Metal. Il n'y a pas encore de rendu de texte/fontes, chargement de textures d'image, clipping GPU, navigation clavier/manette, focus/accessibilité, animations UI, data binding gameplay, système de thèmes ou sérialisation runtime. Les événements Click sont retournés à l'appelant : aucun script ou callback gameplay n'est exécuté automatiquement.
