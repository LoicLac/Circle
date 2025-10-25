# FICHE TECHNIQUE — COURBE HARMONIQUE XY

## 0) Objet
Oscillateur vectoriel « courbe harmonique XY ». Trajectoire \((x(t),y(t))\) composée de harmoniques (1er et 2e) indépendants sur X et Y, contrôlant densité et couleur. Sortie **XY direct** par défaut. **Pas** de pot volume ni d’orientation globale.

---

## 1) Modèle mathématique

### 1.1 Définition
\[
\begin{aligned}
x(\theta)&=A_1\,\sin(\alpha\,\theta) + A_2\,\sin(2\alpha\,\theta+\phi_x),\\
y(\theta)&=B_1\,\sin(\beta\,\theta) + B_2\,\sin(2\beta\,\theta+\phi_y),\\
\theta[n{+}1]&=\theta[n]+2\pi\,\frac{f_\text{rot}}{F_s}\quad(\text{wrap }2\pi).
\end{aligned}
\]

### 1.2 Notes
- **\(\alpha,\beta\)** définissent les rapports de fréquence des fondamentales X et Y.
- **\(A_2/A_1\)** et **\(B_2/B_1\)** colorent X et Y via le 2e harmonique (pairs).
- **\(\phi_x,\phi_y\)** (phases relatives des 2e harmoniques) sculptent l’image stéréo.
- Périodicité dépend de \(\alpha/\beta\) (voir Lissajous) ; en XY direct, la « hauteur » est moins définie qu’en mono‑radius/tangentielle.

---

## 2) Paramètres — impact subjectif

### 2.1 Natifs
| Paramètre | Plage recommandée | Hauteur | Stéréo | Richesse spectrale | Saturation | Timbre |
|---|---:|---|---|---|---|---|
| **\(\alpha\)** (X) | Entier 1→16 (lissé) | Modifie la période X | Cadence L | ↑ si \(\alpha\)↑ | — | Architecture X |
| **\(\beta\)** (Y) | Entier 1→16 (lissé) | Modifie la période Y | Cadence R | ↑ si \(\beta\)↑ | — | Architecture Y |
| **\(A_2/A_1\)** | 0→1 | — | — | **↑** (pairs X) | **↑** si tangentiel après | Couleur X |
| **\(B_2/B_1\)** | 0→1 | — | — | **↑** (pairs Y) | **↑** | Couleur Y |
| **\(\phi_x,\phi_y\)** | 0→2π | — | **Clé stéréo** (alignement/décalage des 2e harmoniques) | Modérée | — | Mise en phase/déphasage des lobes |

### 2.2 Optionnels (ajouts/contrôles)
| Option | Formulation | Effet principal | Remarques |
|---|---|---|---|
| **Detune fin** | \(\alpha\leftarrow\alpha+\delta_\alpha\), \(\beta\leftarrow\beta+\delta_\beta\), \(\delta\in[-0.05,0.05]\) | Épaisseur/battements (**richesse**) | Lissé ; effet « chœur » |
| **Quantization ratio (Q)** | Snap doux de \(\alpha/\beta\) vers rationnels simples (Farey p,q≤8) | Figures nettes (stabilité musicale) | \(Q\in[0,1]\) ; hystérésis |
| **Tangentiel** | Sortie \((x’,y’)\) | **Attaque/HF** | À doser ; booste aigus |
| **Teeth (phase‑step)** | \(\theta\leftarrow\theta+t\,\mathrm{step}(m\theta)\) **band‑limited** | Métallique / sous‑périodes | MinBLEP ou ×2+LP requis |
| **Jitter phase** | Bruit LP 1–3 kHz sur \(\theta\) ou \(\phi_x,\phi_y\) | **Grain**, largeur spectrale | rms≤0.3 |

---

## 3) Projection / génération audio
- **XY direct (défaut)** : \(L=x,\ R=y\) — **\(\phi_x,\phi_y\)** contrôlent l’image ; **Aspect XY** règle l’anisotropie « physique ».
- **Tangentiel (mix optionnel)** : \((x’,y’)\) → attaques/brillance ; sensible à \(A_2/A_1, B_2/B_1\).
- **Mono‑radius (option)** : \(r=\sqrt{x^2+y^2}\) ou \(dr/dt\) → pulsations (hauteur plus lisible).

---

## 4) Mapping validé — **8 potentiomètres**
| Pot | Paramètre | Loi / Plage | Rôle |
|---|---|---|---|
| **P1** | **frot** | Log 0.1 → 400 Hz | Vitesse globale / ressenti « pitch/tempo » |
| **P2** | **\(\alpha\)** | Entier 1 → 16 (lissé) | Complexité X |
| **P3** | **Aspect XY** (\(G_x/G_y\)) | Log 0.25 → 4 | Largeur/équilibre stéréo « physique » |
| **P4** | **\(\beta\)** | Entier 1 → 16 (lissé) | Complexité Y |
| **P5** | **\(A_2/A_1\)** | 0 → 1 | Couleur X (pairs) |
| **P6** | **\(B_2/B_1\)** | 0 → 1 | Couleur Y (pairs) |
| **P7** | **\(\phi_x-\phi_y\)** | 0 → 2π | Image stéréo via phases relatives |
| **P8** | **Detune fin (priorité)** **ou** **Tangentiel mix** | −0.05 → 0.05 **ou** 0 → 1 | Épaisseur/battements **ou** brillance |

---

## 5) Anti‑alias, stabilité, niveau
- **XY sinus pur** : pas d’oversampling requis. Activer **×2 + LP FIR** (32–48 taps) si **Teeth** actif ou **Tangentiel mix** > 0.6.
- **Quantization ratio (Q)** : mélanger continûment \(r=\alpha/\beta\) vers le rationnel \(p/q\) cible ; crossfade 10–20 ms lorsqu’on change d’ancres \((p,q)\).
- **DC‑block** : HPF 1ᵉʳ ordre fc≈5 Hz sur \(x,y\).
- **Normalisation RMS** post‑projection (fenêtre ~150 ms) ; softclip **tanh** sécurité à −1 dBFS.
- **Lissage potars** : EMA fc≈40 Hz ; lissage des entiers pour \(\alpha,\beta\).

---

## 6) Implémentation (performances)
- **Génération** : 4 NCO pour les phases \(\alpha\theta,2\alpha\theta,\beta\theta,2\beta\theta\) + 2 phases fixes \(\phi_x,\phi_y\). Calculer \(\sin\) via LUT ou `arm_sin_f32`.
- **Detune fin** : appliquer \(\delta\) au **contrôle‑rate** (≤500 Hz), lissé.
- **Q (snap)** : déterminer rationnels proches p,q≤8 ; interpolation par \(Q\) avec **hystérésis** pour éviter les bascules.
- **Coût audio** : ~4 sinus + additions → faible.

---

## 7) Tests de validation (acceptation)
1. **Balayage \(\alpha,\beta\)** : 1→16 (lissés) — pas de pops ; RMS stable.
2. **Phases \(\phi_x,\phi_y\)** : 0→2π — image stéréo prévisible ; pas de DC.
3. **\(A_2/A_1, B_2/B_1\)** : 0→1 — montée d’harmoniques pairs sans alias (×2 auto si tangentiel fort).
4. **Detune** : ±0.05 — battements propres ; pas d’alias.
5. **Q** : 0→1 — verrouillage vers rationnels simples sans à‑coups (crossfade OK).

---

## 8) Risques & contre‑mesures
| Risque | Cause | Mitigation |
|---|---|---|
| Alias | Tangentiel fort / Teeth | **×2 + LP FIR** auto si seuils |
| Sauts de figure | Changement d’ancre Farey (Q) | Crossfade 10–20 ms ; hystérésis |
| Zipper | Lecture directe des potars | EMA 40 Hz ; lissage des entiers |
| DC | Dérive/erreurs numériques | HPF 5 Hz sur \(x,y\) |
| Variations de niveau | Morphs multiples | Normalisation RMS + softclip |

---

## 9) Couverture des infos (vérification)
- Définition math complète (1er+2e harmoniques X/Y) ✅  
- Effets subjectifs **natifs** (\(\alpha,\beta,A_2/A_1,B_2/B_1,\phi_x,\phi_y\)) ✅  
- **Options** : Detune, Q (snap), Tangentiel, Teeth, Jitter ✅  
- **Projection** (XY par défaut + alternatives) ✅  
- **Mapping P1..P8** validé (sans orientation ni volume) ✅  
- Anti‑alias, DC‑block, normalisation, lissage ✅  
- Implémentation (NCO, detune, snap) ✅  
- Tests & risques ✅

