# PerfectAutotune — Roadmap vers le meilleur autotune possible

Ce document est la référence de développement. Il doit être lu et mis à jour à chaque session de travail.
Les items ✅ sont livrés, 🔄 en cours, ⬜ à faire.

---

## État actuel (v0.1 — 21 mars 2026)

- ✅ Pipeline DSP fonctionnel : détection YIN → quantification → correction RubberBand LiveShifter
- ✅ Build VST3 qui se charge dans FL Studio
- ✅ Paramètres : Key, Scale, Retune Speed, Threshold, Formant
- ✅ UI minimale (knobs basiques, selectors)
- ✅ Correction audible (T-Pain à 0ms, naturel à 50ms+)

---

## Priorité 1 — UI/UX (prochain sprint)

### Tuning Meter (affichage pitch en temps réel)
- Afficher la note détectée et la note cible en temps réel
- Barre ou aiguille montrant l'écart en cents entre le pitch actuel et la note corrigée
- Implémentation : `juce::Timer` + atomic float partagé entre audio thread et UI thread

### Amélioration visuelle générale
- Couleurs cohérentes (palette sombre type Auto-Tune Pro)
- Labels clairs sur chaque contrôle
- Affichage du nom de la note cible (ex. "A3", "C#4")
- Taille d'interface : agrandir à 500×350 minimum
- Remplacer `juce::Font::Font(float)` déprécié par `juce::FontOptions`

### Wet/Dry mix
- Ajouter un paramètre Mix (0–100%) pour blender signal original et signal corrigé
- Permet une correction transparente sans couper l'expressivité

---

## Priorité 2 — Qualité DSP

### Amélioration détection de pitch
- Problème actuel : YIN bloc-par-bloc peut manquer des transitions rapides
- Solution : fenêtre glissante avec overlap (ex. 75%) pour meilleure continuité
- Alternative : intégrer la lib `aubio` (pYIN) pour une détection plus robuste

### Gestion du silence / breath
- Actuellement : signal sous le threshold = pass-through
- Amélioration : crossfade doux au lieu d'une coupure abrupte quand le signal revient
- Paramètre "Hold" : maintient la dernière note corrigée pendant X ms après la fin du son

### Latence
- Mesurer et reporter `getLatencySamples()` correctement pour la PDC de FL Studio
- Objectif : < 50ms de latence totale perçue

---

## Priorité 3 — Fonctionnalités avancées

### Graph Mode (édition visuelle du pitch)
- Afficher l'historique du contour de pitch dans le temps (type piano roll)
- Permettre l'édition manuelle segment par segment
- Architecture : buffer circulaire d'historique de pitch → `juce::Component` custom dessiné avec `juce::Graphics`
- Post-recording uniquement dans un premier temps (pas en temps réel)

### MIDI Learn / Input
- Permettre de dicter la note cible via MIDI (comme GSnap)
- Utile pour du re-pitching créatif

### Vibrato Control
- Paramètre "Snap Min" : laisse passer le vibrato naturel sous un certain seuil de variation
- Paramètre "Snap Max" : plafonne la correction pour éviter les sauts d'octave

### Polyphonie (ambitieux)
- Intégrer pYIN (via `aubio`) pour mieux gérer les signaux ambigus
- Ou CREPE (réseau de neurones via ONNX Runtime) pour une détection haute précision
- Traitement multi-voix via source separation (Demucs) en pré-processing

---

## Priorité 4 — Robustesse et distribution

### Tests
- Test unitaire DSP : sinus 432 Hz → vérifier correction vers 440 Hz (La)
- Test d'artefacts : écoute correction à 0ms, 50ms, 200ms sur voix réelle
- Test PDC dans FL Studio (alignement temporel avec piste non traitée)

### Packaging
- Script de déploiement automatique (copie vers `C:\Program Files\VST3\` avec élévation)
- Versioning dans le CMakeLists.txt et le JUCE plugin metadata
- Icône du plugin

### Licence
- RubberBand est GPL → le plugin doit rester open-source, OU acheter la licence commerciale (~£65)
- Décider avant toute distribution publique

---

## Référence : paramètres cibles vs standards commerciaux

| Feature | Actuel | Objectif | Auto-Tune Pro |
|---------|--------|----------|---------------|
| Retune Speed | ✅ 0–200ms | ✅ | ✅ |
| Formant correction | ✅ (RubberBand) | ✅ | ✅ |
| Key / Scale | ✅ | ✅ | ✅ |
| Tuning meter | ⬜ | Priorité 1 | ✅ |
| Wet/Dry | ⬜ | Priorité 1 | ✅ |
| Graph mode | ⬜ | Priorité 3 | ✅ |
| Vibrato control | ⬜ | Priorité 3 | ✅ |
| MIDI input | ⬜ | Priorité 3 | ✅ |
| Polyphonie | ⬜ | Priorité 4 | ✅ |

---

## Convention de mise à jour

- Cocher ✅ dès qu'une feature est livrée et testée dans FL Studio
- Ajouter les bugs découverts en session directement dans la section concernée
- Déplacer les items terminés vers "État actuel" avec la date de livraison
