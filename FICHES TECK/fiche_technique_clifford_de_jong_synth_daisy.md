# FICHE TECHNIQUE — CLIFFORD / DE JONG (itératifs)

## 0) Objet
Oscillateur vectoriel basé sur des attracteurs itératifs de type **Clifford** et **De Jong**. La trajectoire \((x_n,y_n)\) résulte d’une **récurrence non linéaire** contrôlée par \(a,b,c,d\) et un **taux d’itération** \(s\). Sortie **XY direct** par défaut. **Pas** de pot volume ni d’orientation globale.

---

## 1) Modèle mathématique

### 1.1 Définitions
**Clifford**
\[
\begin{aligned}
x_{n+1}&=\sin(a\,y_n)+c\,\cos(a\,x_n)\\
y_{n+1}&=\sin(b\,x_n)+d\,\cos(b\,y_n)
\end{aligned}
\]

**De Jong** (variante courante)
\[
\begin{aligned}
x_{n+1}&=\sin(a\,y_n)-\cos(b\,x_n)\\
y_{n+1}&=\sin(c\,x_n)-\cos(d\,y_n)
\end{aligned}
\]

On choisit l’une ou l’autre famille via un **sélecteur de modèle** (paramètre interne, pas sur potar par défaut).

### 1.2 Horloge d’itération (audio)
Par échantillon, exécuter \(N=\lfloor s\rfloor\) itérations entières et gérer la **fraction** \(\alpha=s-N\) :
- Option A (simple) : itérer \(N\) fois, puis **interpoler linéairement** entre l’état après \(N\) et l’état après \(N+1\).
- Option B (précise) : itérer \(N+1\) fois et **crossfader** la sortie XY entre \(N\) et \(N+1\) avec poids \(\alpha\).

---

## 2) Paramètres — impact subjectif

### 2.1 Natifs
| Paramètre | Plage recommandée | Hauteur | Stéréo | Richesse spectrale | Saturation | Timbre |
|---|---:|---|---|---|---|---|
| **a** | −3.0 → +3.0 | Indéfinie | Répartition X↔Y (axes) | ↑ près de valeurs « résonantes » | Pics locaux possibles | Structure des amas |
| **b** | −3.0 → +3.0 | — | Complément de a | Idem | Idem | Symétries principales |
| **c** | −3.0 → +3.0 | — | Équilibre L/R | **↑** si |c| grand (tracés serrés) | ↑ localisée | Épaisseur/entrelacs |
| **d** | −3.0 → +3.0 | — | Idem | Idem | Idem | Finesse/filaments |

### 2.2 Optionnels (ajouts/contrôles)
| Option | Formulation | Effet principal | Remarques |
|---|---|---|---|
| **Taux d’itération** \(s\) | \(N=\lfloor s\rfloor\), fraction \(\alpha=s-N\) | Déplace le **centre de gravité spectral** (ressenti « hauteur/énergie ») | 0.5→6 (log) recommandé |
| **Leak / Damping** \(\mu\) | \(\mathbf{x}_{n+1}\leftarrow (1-\mu)\,\mathbf{f}(\mathbf{x}_n)+\mu\,\mathbf{x}_n\) | Stabilise, lisse, réduit la densité | 0→0.5 (lin) |
| **Jitter états** | Bruit LP additif sur \(x_n,y_n\) | **Grain**, largeur spectrale | LP 1–3 kHz, rms≤0.2 |
| **Quantization sym.** \(Q\) | Snap doux vers contraintes (ex. b→a, d→−c) | Figures nettes, stéréo régulière | \(Q\in[0,1]\), en menu/toggle |
| **Tangentiel** | Sortie via \((x’,y’)\) | **Attaques/HF** | Mix post, à doser |
| **Courbure** \(\kappa\) | Mix XY↔\(\kappa\) | **Grain sifflant** | \(\epsilon\sim10^{-6}\), lisser dérivées |

---

## 3) Projection / génération audio
- **XY direct (défaut)** : \(L=x,\ R=y\) — lecture robuste des amas/filaments.
- **Tangentiel (mix optionnel)** : \((x’,y’)\) pour brillance et « mordant ».
- **Curvature mix (option)** : crossfade XY↔\(\kappa\) pour grain contrôlé.
- **Mono‑radius** possible mais l’intérêt principal reste **stéréo XY**.

---

## 4) Mapping validé — **8 potentiomètres**
| Pot | Paramètre | Loi / Plage | Rôle |
|---|---|---|---|
| **P1** | **Taux d’itération** \(s\) | 0.5 → 6 (log) | Énergie/« hauteur » ressentie |
| **P2** | **a** | −3.0 → +3.0 | Topologie (axes), timbre |
| **P3** | **Aspect XY** (\(G_x/G_y\)) | 0.25 → 4 (log) | Largeur/équilibre stéréo « physique » |
| **P4** | **b** | −3.0 → +3.0 | Complément de a |
| **P5** | **c** | −3.0 → +3.0 | Épaisseur / entrelacs |
| **P6** | **d** | −3.0 → +3.0 | Finesse / symétries |
| **P7** | **Jitter** (rms) | 0 → 0.2 (LP 1–3 kHz) | Grain / largeur spectrale |
| **P8** | **Leak** \(\mu\) | 0 → 0.5 (lin) | Stabilité ↔ nervosité globale |

*Variante : P8 = **Tangentiel mix** si les textures « mordantes » sont prioritaires.*

---

## 5) Anti‑alias, stabilité, niveau
- **Clamp doux** des états (ex. `tanh`) : \(|x|,|y|\lesssim 2.0\) pour éviter envolées numériques.
- **DC‑block** : HPF 1ᵉʳ ordre fc≈5 Hz sur \(x,y\).
- **Normalisation RMS** post‑projection (fenêtre ~150 ms) ; softclip **tanh** sécurité à −1 dBFS.
- **Sur‑échantillonnage** : activer **×2 + LP FIR** (32–48 taps) si **Tangentiel** très fort ou **Jitter** > 0.15.
- **Lissage potars** : EMA fc≈40 Hz ; **crossfade 10–20 ms** des sorties lorsque \(a,b,c,d\) changent (évite « sauts de nuage »).

---

## 6) Implémentation (performances)
- **Boucle par échantillon** :
  1) Lire \(s\) → \(N,\alpha\).  
  2) Itérer \(N\) fois \(\mathbf{x}\leftarrow\mathbf{f}(\mathbf{x})\) (modèle choisi), avec **leak** \(\mu\) appliqué à chaque sous‑itération.  
  3) Calculer un état supplémentaire (\(N+1\)) et **interpoler/crossfader** avec poids \(\alpha\).  
  4) HPF → Aspect XY → normalisation RMS → softclip → sortie L/R.
- **Coût** : s jusqu’à ~4 confortable sur Daisy (M7) ; >4 à réserver aux presets « denses ».

---

## 7) Tests de validation (acceptation)
1. **Balayage \(s\)** : 0.5→6 — contrôle de la densité/énergie sans alias (×2 si besoin).
2. **a,b,c,d** : −3→+3 (trajectoires diverses) — vérifier continuité via crossfade ; pas de pops.
3. **Leak \(\mu\)** : 0→0.5 — passage filamenteux→vaporeux ; niveau RMS stable.
4. **Jitter** : 0→0.2 rms — grain maîtrisé, pas d’alias (×2 si >0.15).
5. **Tangentiel (si utilisé)** : mix 0→1 — brillance sans clipping (softclip protège).

---

## 8) Risques & contre‑mesures
| Risque | Cause | Mitigation |
|---|---|---|
| Instabilité numérique | Paramètres extrêmes, accumulation d’itérations | Clamp tanh des états ; leak \(\mu\) ; s borné |
| Alias en aigu | Tangentiel fort / jitter élevé | **×2 + LP FIR** au‑delà des seuils |
| Sauts de motif | Variation brusque de \(a,b,c,d\) | **Crossfade** 10–20 ms des sorties |
| DC / recentrage | Drift d’états | **HPF 5 Hz** ; normalisation RMS |
| Variations de niveau | Morphs multiples | Normalisation RMS + softclip |
| Zipper | Lecture directe des potars | **EMA 40 Hz** ; hystérésis

---

## 9) Couverture des infos (vérification)
- Définition math complète (Clifford & De Jong, horloge s) ✅  
- Effets subjectifs **natifs** (a,b,c,d) ✅  
- **Options** : s, Leak, Jitter, Quantization sym., Tangentiel, Courbure ✅  
- **Projection** (XY par défaut + alternatives) ✅  
- **Mapping P1..P8** validé (P8=Leak par défaut) ✅  
- Anti‑alias, DC‑block, normalisation, lissage ✅  
- Implémentation & coût ✅  
- Tests & risques ✅

