# Phase 15 — Éclairage dynamique et ombres

Cette phase ajoute un système d'éclairage natif utilisable par le renderer OpenGL.

## Types et limites

- `DirectionalLight` : direction, couleur, intensité, activation.
- `PointLight` : position, couleur, intensité, portée, activation.
- `LightingEnvironment` : lumière ambiante et collections de lumières.
- `ShadowMap` : texture de profondeur fournie par l'application hôte, matrice lumière-vue-projection et biais anti-acné.

Le renderer accepte jusqu'à 4 lumières directionnelles et 8 lumières ponctuelles actives par appel de dessin. Les lumières ponctuelles utilisent une atténuation selon la distance et la portée. Les lumières directionnelles et ponctuelles contribuent à la diffusion et à un terme spéculaire dépendant de la rugosité du matériau.

## Ombres

Le shader échantillonne une shadow map de profondeur fournie par l'hôte. Il projette les sommets dans l'espace lumière, compare la profondeur et applique un filtrage PCF 3×3. Le biais est configurable.

Important : cette phase fournit la réception des ombres, pas encore leur production automatique. L'application hôte doit créer le framebuffer de profondeur, rendre la scène depuis la lumière et fournir l'identifiant de texture OpenGL ainsi que la matrice correspondante. Le renderer ne crée pas encore le framebuffer ni la shadow map.

## API

Utiliser la surcharge `draw_mesh` avec un `LightingEnvironment`, et éventuellement un `ShadowMap`. Les données de positions de lumières et la matrice de shadow map doivent être exprimées dans le même espace local que les positions des sommets transmis pour ce dessin. La création du contexte OpenGL et des ressources de profondeur reste à la charge de l'hôte.

## Validation et tests

Les fonctions `is_valid_lighting` et `is_valid_shadow_map` vérifient les plages, les nombres maximums de lumières, les portées et les paramètres de profondeur. Les tests couvrent les valeurs valides/invalides, la limite de huit lumières ponctuelles et les paramètres d'ombre.

## Limites restantes

- Pas encore de génération de shadow map intégrée (framebuffer/depth pass).
- Pas de cascaded shadow maps, ombres ponctuelles cubemap ou ombres multi-lumières.
- Pas de gestion de lumières dans l'inspecteur Qt/Python ni synchronisation automatique avec les composants de scène historiques.
- Pas de gestion de volume lumineux, IBL, probes ou éclairage global.
- Les normales et positions sont utilisées dans l'espace des sommets du maillage ; une matrice monde et une matrice normale dédiées devront être fournies lors de l'intégration complète scène/caméra.
- Les tests natifs ont été ajoutés mais ne sont pas exécutés : la compilation globale est réservée à la fin du projet.
