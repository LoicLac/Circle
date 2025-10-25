# FICHE TECHNIQUE — ROSE POLAIRE

## 0) Objet
Oscillateur vectoriel « rose polaire ». Trajectoire \((x(t),y(t))\) dérivée de \(r(t)=R\cos(k t)\), offrant des **pétales** dont le nombre dépend de \(k\). Sortie **XY direct** par défaut. **Pas** de pot volume ni d’orientation globale.

---

## 1) Modèle mathématique

### 1.1 Définition
\[
\begin{aligned}
&r(t)=R\,\mathrm{sgn}(\cos(k t))\,|\cos(k t)|^{\gamma},\quad k>0,\ \gamma>0\\
&x(t)=r(t)\cos t,\qquad y(t)=r(t)\sin t,\\
&t\equiv\theta,\quad \theta[n{+}1]=\theta[n]+2\pi\,\frac{f_\text{rot}}{F_s}\ \ (\text{wrap }2\pi)
\end{aligned}
\]
- La **forme standard** est \(r=R\cos(k t)\). L’exposant \(\gamma\) ("acuité") accentue/arrondit les lobes tout en **préservant la parité du signe** via \(\mathrm{sgn}\).  
- **Nombre de pétales** : \(k\) si \(k\) impair, **\(2k\)** si \(k\) pair.

### 1.2 Périodicité
- Période géométrique en \(t\) = \(\pi\) si \(k\) impair, \(\pi\) pour \(k\) pair aussi (symétrie de signe) ; la **boucle XY** se referme sur \(2\pi\).  
- En **mono‑radius** \(r(t)\), le motif présente \(k\) (impair) ou \(2k\) (pair) maxima par tour → sensation de « pulsation » à environ \(f_\text{rot}\times\{k,2k\}\).

---

## 2) Paramètres — impact subjectif

### 2.1 Natifs
| Paramètre | Plage recommandée | Hauteur | Stéréo | Richesse spectrale | Saturation | Timbre |
|---|---:|---|---|---|---|---|
| **k** (pétales) | Entier 1→24 (lissé) | Multiplie la périodicité perçue en mono | Alternances L/R selon les pétales | **↑** avec k | Pics locaux possibles | « Fleur » de plus en plus dense |
| **\(\gamma\)** (acuité) | 0.5→4.0 | — | Renforce l’énergie près des lobes | **↑** si \(\gamma\)↑ | **↑** (pentes) | Pétales ronds → aigus/pointus |

### 2.2 Optionnels (ajouts/contrôles)
| Option | Formulation | Effet principal | Remarques |
|---|---|---|---|
| **Teeth radial** | \(r\leftarrow r\,[1+t\,S(m t)]\), \(S\)=saw/step **band‑limited** | **↑ richesse**, **↑ saturation** (formants métalliques) | MinBLEP ou ×2+LP requis |
| **Time‑warp lobes** | \(\theta\leftarrow\theta+\alpha\,\sin(k\theta)\), \(\mathbb{E}[\cdot]=0\) | Met en avant les lobes (micro‑FM rythmique) | Conserver \(\mathbb{E}[d\theta/dt]=\omega\) |
| **Jitter** (\(r\) ou \(\theta\)) | Bruit LP 1–3 kHz | **Grain**, largeur spectrale | rms≤0.3 |
| **Tangentiel** | Sortie \((x’,y’)\) | **Attaques/HF** | À doser ; booste aigus |
| **Curvature \(\kappa\)** | Mix XY↔\(\kappa\) | **Grain** | \(\epsilon\sim10^{-6}\), lisser dérivées |

---

## 3) Projection / génération audio
- **XY direct (défaut)** : \(L=x,\ R=y\) — lecture claire des pétales en stéréo.  
- **Mono‑radius (option)** : \(r\) ou \(dr/dt\) → pulses liées au nombre de pétales (très musical).  
- **Tangentiel (mix optionnel)** : \((x’,y’)\) → attaques/brillance.

---

## 4) Mapping validé — **8 potentiomètres**
| Pot | Paramètre | Loi / Plage | Rôle |
|---|---|---|---|
| **P1** | **frot** | Log 0.1 → 400 Hz | Hauteur / vitesse de parcours |
| **P2** | **k** | Entier 1 → 24 (lissé) | Densité de pétales (structure/pseudo‑pitch en mono) |
| **P3** | **Aspect XY** (\(G_x/G_y\)) | Log 0.25 → 4 | Largeur/équilibre stéréo « physique » |
| **P4** | **\(\gamma\)** (acuité) | 0.5 → 4.0 | Douceur↔acéré |
| **P5** | **Teeth — profondeur** \(t\) | 0 → 1 | Richesse & saturation |
| **P6** | **Teeth — densité** \(m\) | Entier 1 → 32 | Espacement des formants |
| **P7** | **Time‑warp lobes** \(\alpha\) | 0 → 0.5 | Mouvement / accent des lobes |
| **P8** | **Tangentiel mix** | 0 (XY) → 1 (x’,y’) | Brillance / attaque |

---

## 5) Anti‑alias, stabilité, niveau
- **Teeth/steps** ou **Tangentiel fort** : activer **×2 interne + LP FIR** (32–48 taps) si \(t>0.3\) ou mix tangentiel > 0.6.  
- **DC‑block** : HPF 1ᵉʳ ordre fc≈5 Hz sur \(x,y\).  
- **Normalisation RMS** post‑projection (fenêtre ~150 ms) ; softclip **tanh** sécurité à −1 dBFS.  
- **Lissage potars** : EMA fc≈40 Hz ; lissage des transitions d’entiers pour \(k\).

---

## 6) Implémentation (performances)
- **Génération** : 3 sinus/LUT par échantillon (\(\cos t, \sin t, \cos(k t)\)).  
- **Acuité** : appliquer \(\gamma\) au **contrôle‑rate** si LUT (table \(|\cos(kt)|^{\gamma}\)), ou calcul direct `powf` avec \(\gamma\) lissé.  
- **Time‑warp** : injection sur \(\theta\) avec renormalisation de la moyenne (préserver \(f_\text{rot}\)).  
- **Coût audio** : faible.

---

## 7) Tests de validation (acceptation)
1. **Balayage k** : 1→24 (lissé) — continuité sans pops ; RMS ±1 dB.  
2. **\(\gamma\)** : 0.5→4 → montée d’harmoniques progressive (×2 auto si nécessaire).  
3. **Teeth** : \(t=0→1\), \(m\in\{1,4,8,16,32\}\) — MinBLEP/×2+LP efficaces.  
4. **Time‑warp** : \(\alpha=0→0.5\) — accent des lobes sans dériver la hauteur moyenne (mesure en mono‑radius).  
5. **Tangentiel mix** : 0→1 — brillance maîtrisée (softclip protège).

---

## 8) Risques & contre‑mesures
| Risque | Cause | Mitigation |
|---|---|---|
| Alias aigu | Teeth élevés / dérivées | MinBLEP ou ×2+LP auto (seuils) |
| Variations de niveau | Morphs k, \(\gamma\), t, \(\alpha\) | Normalisation RMS + softclip |
| DC / recentrage | Erreurs numériques / warp | HPF 5 Hz ; renorm. vitesse moyenne |
| Zipper | Lecture directe des potars | EMA 40 Hz ; lissage des entiers (k) |

---

## 9) Couverture des infos (vérification)
- Définition math complète (\(r=R\cos(kt)\) avec acuité \(\gamma\)) ✅  
- Effets subjectifs **natifs** (k, \(\gamma\)) ✅  
- **Options** : Teeth radial, Time‑warp lobes, Jitter, Tangentiel, Courbure ✅  
- **Projection** (XY par défaut + alternatives) ✅  
- **Mapping P1..P8** validé (sans orientation ni volume) ✅  
- Anti‑alias, DC‑block, normalisation, lissage ✅  
- Implémentation (LUT/powf, warp) ✅  
- Tests & risques ✅

