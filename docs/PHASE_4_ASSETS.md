# Phase 4 — importation avancée des ressources

## Fonctionnalités ajoutées

- Import multiple depuis le menu **Ressources > Importer des ressources…** ou la barre d'outils.
- Formats image acceptés : PNG, JPG, JPEG, BMP et GIF. L'éditeur vérifie que l'image peut être décodée avant de la copier dans le projet.
- Réglages des spritesheets à l'import : nombre de colonnes, nombre de lignes et cadence en images par seconde.
- Formats de modèles 3D reconnus et validés à l'import : OBJ, GLB, glTF 2.x et FBX.
- Lecture des sommets et faces des fichiers OBJ, puis aperçu de leur maillage dans la vue 3D.
- Formats audio acceptés et copiés dans le projet : WAV, OGG et MP3.
- Chaque ressource est copiée dans le dossier correspondant sous `Assets` et reçoit un manifeste `.mo2asset` contenant son type, son chemin et ses métadonnées.
- L'arborescence Projet affiche les ressources importées. Un double-clic crée un objet de scène avec son composant adapté : `SpriteRenderer`, `ModelRenderer` ou `AudioSource`.
- Les spritesheets s'animent dans l'aperçu 2D selon les colonnes, lignes et FPS enregistrés. Le bouclage et le démarrage de l'animation sont mémorisés dans le composant.
- Les objets de modèle OBJ reçoivent un matériau de base dont la couleur unie est stockée dans les propriétés du composant ; les contrôles d'édition de matériau dans l'inspecteur restent à ajouter.

## Limites actuelles

- OBJ est le seul format de modèle dont le maillage est actuellement décodé et dessiné dans la vue 3D.
- GLB, glTF et FBX sont reconnus, contrôlés et importés, mais leur décodage de maillage dans la vue n'est pas encore implémenté.
- Les matériaux sont encore limités à une couleur unie stockée dans le composant : pas encore de contrôles d'édition dédiés, de textures UV, de matériaux PBR ni de lecture complète des fichiers MTL.
- Les ressources audio sont importées et associées à un composant, mais la lecture audio de l'éditeur/runtime reste à raccorder.
- Les spritesheets sont animées comme séquences d'images ; le rigging, les squelettes et les animations de personnages 3D ne sont pas inclus dans cette phase.
- L'importation de ressources ne modifie pas la grammaire du langage Mo2-3D ni ses procédés de personnage déjà définis.

## Tests

Les tests couvrent la validation et la lecture OBJ, la copie des ressources, l'écriture des manifestes, les métadonnées de spritesheets et l'intégration des composants de rendu dans l'éditeur.
