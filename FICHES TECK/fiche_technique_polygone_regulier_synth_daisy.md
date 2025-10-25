# FICHE TECHNIQUE — POLYGONE RÉGULIER

## 0) Objet
Oscillateur vectoriel « polygone régulier ». Trajectoire \((x(t),y(t))\) présentant **N coins** par révolution. Deux implémentations stables sont proposées (coins réglables). Sortie **XY direct** par défaut. **Pas** de pot volume ni d’orientation globale.

---

## 1) Modèle mathématique

### 1.1 Périodicité et principe
Accumulateur de phase : \(\theta[n{+}1]=\theta[n]+2\pi\,\dfrac{f_\text{rot}}{F_s}\) (wrap \(2\pi\)). La figure **se referme en 2π** (une révolution). Les \(N\) coins produisent **N événements** par tour → enrichissement spectral, **sans** changer la fondamentale (liée à \(f_\text{rot}\)).

### 1.2 Implémentation A — « fonction de support » (arêtes droites)
Polygone régulier inscrit dans un cercle de rayon \(R\). On construit un rayon « clampé » vers l’arête locale :
\[
\begin{aligned}
&\phi = \mathrm{wrap}_{2\pi/N}(\theta) - \tfrac{\pi}{N},\quad c = \cos(\pi/N),\\
&r_\text{poly}(\theta) = \frac{R\,c}{\max(\epsilon,\,\cos\phi)}.\qquad (\epsilon>0)
\end{aligned}
\]
**Coins lissés** par remplacement \(\cos\phi\mapsto \mathrm{softcos}_\kappa(\phi)\) (p. ex. \(\mathrm{softabs}\) / softmax) contrôlé par un paramètre de **rondeur** \(p\).

### 1.3 Implémentation B — « superellipse N‑fold » (coins réglables, simple CPU)
\[
r(\theta)=\Big(|\cos(N\theta)|^{2/p}+|\sin(N\theta)|^{2/p}\Big)^{-1/2},\quad p>0
\]
Puis : \(x=r\cos\theta,\ y=r\sin\theta\).
- Grand \(p\) → coins durs (timbre brillant). Petit \(p\) → arrondi.
- Symétrie N‑plis ; fermeture en 2π (\(x,y\) tournent à \(\theta\)).

> **Choix pratique** : Implémentation **B** recommandée (table unique \(r(\theta)\), coût faible). Implémentation **A** utile si l’on veut des **arêtes rigoureusement droites**.

---

## 2) Paramètres — impact subjectif

### 2.1 Natifs
| Paramètre | Plage recommandée | Hauteur | Stéréo | Richesse spectrale | Saturation | Timbre |
|---|---:|---|---|---|---|---|
| **N** (nombre de côtés) | Entier 3→24 (lissé) | Fondamentale inchangée | Alternances L/R plus fréquentes quand N↑ | **↑** (N coins/tour) | **↑** si coins durs | Rond (N bas) → « cristal » (N haut) |
| **p** (rondeur des coins) | 1→16 (log) | — | Répartition XY autour des coins | **↑** quand p↑ | **↑** (pentes) | Doux→anguleux |

### 2.2 Optionnels (ajouts/contrôles)
| Option | Formulation | Effet principal | Remarques |
|---|---|---|---|
| **Teeth (crénelage)** | \(r\leftarrow r\,[1+t\,S(m\theta)]\) (saw/step **band‑limited**) | **↑ richesse**, **↑ saturation** | MinBLEP ou ×2+LP requis |
| **Time‑warp** | \(\theta\leftarrow\theta+\alpha W(k\theta)\), \(\mathbb{E}[W]=0\) | Mouvement, micro‑FM | Conserver moyenne de \(d\theta/dt\) |
| **Jitter** | Bruit LP 1–3 kHz sur \(r\) ou \(\theta\) | **Grain** / largeur spectrale | rms≤0.3 |
| **Tangentiel** | Sortie \((x’,y’)\) | **Attaques/HF** | À doser ; booste aigus |

---

## 3) Projection / génération audio
- **XY direct (défaut)** : \(L=x,\ R=y\) — image « oscillo » lisible ; coins mis en avant.
- **Tangentiel (mix optionnel)** : \((x’,y’)\) pour brillance/attaques.
- **Mono‑radius (option)** : \(r\) ou \(dr/dt\) pour pulses synchrones aux coins.

---

## 4) Mapping validé — **8 potentiomètres**
| Pot | Paramètre | Loi / Plage | Rôle |
|---|---|---|---|
| **P1** | **frot** | Log 0.1 → 400 Hz | Hauteur / vitesse de parcours |
| **P2** | **N** | Entier 3 → 24 (lissé) | Nombre de coins / richesse rythmique |
| **P3** | **Aspect XY** (\(G_x/G_y\)) | Log 0.25 → 4 | Largeur/équilibre stéréo « physique » |
| **P4** | **p (rondeur)** | 1 → 16 (log) | Douceur↔angulosité |
| **P5** | **Teeth — profondeur** \(t\) | 0 → 1 | Richesse & saturation |
| **P6** | **Teeth — densité** \(m\) | Entier 1 → 32 | Position/espacement des formants |
| **P7** | **Time‑warp** \(\alpha\) | 0 → 0.5 | Mouvement / micro‑FM |
| **P8** | **Tangentiel mix** | 0 (XY) → 1 (x’,y’) | Brillance / attaque |

---

## 5) Anti‑alias, stabilité, niveau
- **Teeth/steps** ou **Tangentiel fort** : activer **×2 interne + LP FIR** (32–48 taps) si \(t>0.3\) ou mix tangentiel > 0.6.
- **Jitter** : bruit LP 1–3 kHz ; clamp rms ≤ 0.3.
- **DC‑block** : HPF 1er ordre fc≈5 Hz sur \(x,y\).
- **Normalisation RMS** post‑projection (fenêtre ~150 ms) ; softclip **tanh** sécurité à −1 dBFS.
- **Lissage potars** : EMA fc≈40 Hz ; lissage des transitions d’entiers pour \(N\).

---

## 6) Implémentation (performances)
- **Tables** : LUT sin/cos 2048–4096 pts ; **table r(\theta)** 2048–4096 pts (implémentation B).
- **Régénération r(\theta)** : au **taux contrôle** (100–500 Hz) lorsque \(N,p,t,\alpha\) changent ; interpolation 4‑points.
- **Implémentation A** : prévoir \(\epsilon\) (\(~10^{-4}\)) et une **softcos** contrôlée par \(p\) pour éviter les infinis aux arêtes.
- **Coût audio** : 2 fetch LUT sin/cos + 1 fetch LUT r + multiplications → faible.

---

## 7) Tests de validation (acceptation)
1. **Balayage N** : 3→24 (lissé) — continuité sans pops ; RMS ±1 dB.
2. **p** : 1→16 — montée harmonique progressive ; pas d’alias (×2 auto si nécessaire).
3. **Teeth** : \(t=0→1\), \(m\in\{1,4,8,16,32\}\) — MinBLEP/×2+LP efficaces.
4. **Time‑warp** : \(\alpha=0→0.5\) — conservation de la hauteur moyenne (mono‑radius).
5. **Tangentiel mix** : 0→1 — brillance maîtrisée (softclip protège).

---

## 8) Risques & contre‑mesures
| Risque | Cause | Mitigation |
|---|---|---|
| Alias aigu | Teeth élevés / dérivées | MinBLEP ou ×2+LP auto (seuils) |
| Sauts de motif | Changement brusque de N | Lissage + crossfade table 10–20 ms |
| Variations de niveau | Morphs p,t,\alpha | Normalisation RMS + softclip |
| DC / recentrage | Erreurs numériques | HPF 5 Hz ; wrap strict |
| Zipper | Lecture directe des potars | EMA 40 Hz ; hystérésis re‑table |

---

## 9) Couverture des infos (vérification)
- Définition math complète (A & B) ✅  
- Effets subjectifs **natifs** (N,p) ✅  
- **Options** : Teeth, Time‑warp, Jitter, Tangentiel ✅  
- **Projection** (XY par défaut + alternatives) ✅  
- **Mapping P1..P8** validé (sans orientation ni volume) ✅  
- Anti‑alias, DC‑block, normalisation, lissage ✅  
- Implémentation (tables, softcos/epsilon) ✅  
- Tests & risques ✅

