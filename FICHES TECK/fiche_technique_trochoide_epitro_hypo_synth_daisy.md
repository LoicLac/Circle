# FICHE TECHNIQUE — TROCHOÏDE (Epitro/Hypo)

## 0) Objet
Oscillateur vectoriel basé sur les trochoïdes (épitrochoïdes/hypotrochoïdes). La trajectoire \((x(t),y(t))\) est contrôlée par le **ratio k** et l’**offset stylo δ**, avec morphing **épi↔hypo**. Sortie **XY direct** par défaut. **Pas** de pot volume ni d’orientation globale.

---

## 1) Modèle mathématique

### 1.1 Définition
Soit \(s\in\{+1,-1\}\) (\(+1\)=épitrochoïde, \(-1\)=hypotrochoïde). Avec \(R>0\) (grand rayon), \(r>0\) (petit rayon), \(d\ge0\) (offset stylo) :
\[
\begin{aligned}
&k=\frac{R+s\,r}{r} \quad (>0),\qquad \delta=\frac{d}{r},\\
&x(\theta)= (R+s\,r)\cos\theta - d\cos(k\,\theta),\\
&y(\theta)= (R+s\,r)\sin\theta - d\sin(k\,\theta),\\
&\theta[n{+}1]=\theta[n]+2\pi\,\frac{f_\text{rot}}{F_s}\quad(\text{wrap }2\pi).
\end{aligned}
\]
**Paramètres réduits utilisés en pratique** : \(k>0\), \(\delta\ge0\), \(s\in\{-1,+1\}\). L’échelle (niveau) est gérée ailleurs.

### 1.2 Notes
- Courbe **fermée** si \(k=p/q\) rationnel (p,q entiers réduits). Plus p,q sont grands, plus la figure est complexe (beaucoup de boucles/fleurs).
- \(\delta\) module la « spikiness »/présence des boucles internes.

---

## 2) Paramètres — impact subjectif

### 2.1 Natifs
| Paramètre | Plage recommandée | Hauteur | Stéréo | Richesse spectrale | Saturation | Timbre |
|---|---:|---|---|---|---|---|
| **k** (ratio) | Réel 0.5→16 (snap vers \(p/q\)) | Modifie la périodicité (mono‑radius/tangentielle) | Cadence d’alternance L/R liée à \(p,q\) | ↑ avec complexité (p,q élevés) | Pics locaux si extrêmes | Structure globale (rosaces) |
| **\(\delta=d/r\)** (offset) | 0→2 | — | Change répartition d’énergie XY | **↑** si cusps/pics | **↑** quand \(\delta\) fort | Spikiness, boucles internes |
| **\(s\)** (épi/hypo) | −1 → +1 (continu) | — | Change la symétrie L/R | Déplace où se concentre l’énergie HF | Possible aux raccords | Caractère « extérieur » vs « intérieur » |

### 2.2 Optionnels (ajouts/contrôles)
| Option | Formulation | Effet principal | Remarques |
|---|---|---|---|
| **Quantization ratio (Q)** | Snap doux de \(k\) vers \(p/q\) (Farey p,q≤16), poids \(Q\in[0,1]\) | Stabilité « note » en mono | Figures nettes, musical |
| **Ratio‑drift** | \(k(t)=k_0+\Delta k\,\sin(2\pi f_d t)\) (lent) | Micro‑vagues de pitch | Morphing continu entre \(p/q\) |
| **Time‑warp** | \(\theta\leftarrow\theta+\alpha W(m\theta)\), \(\mathbb{E}[W]=0\) | Mouvement/micro‑FM | Respiration sans changer k |
| **Teeth (crénelage)** | Crénelage BL sur \(r\) ou \(\theta\), profondeur \(t\), densité \(m\) | **↑ richesse**, **↑ saturation** | MinBLEP ou ×2+LP requis |
| **Jitter (θ/r)** | Bruit LP 1–3 kHz | **Grain**, largeur spectrale | Limiter rms≤0.3 |
| **Tangentiel** | Sortie via \((x’,y’)\) | **Attaque/HF** | À doser ; booste aigus |
| **Courbure \(\kappa\)** | Mix XY↔\(\kappa\) | **Grain** | \(\epsilon\sim10^{-6}\), lisser dérivées |

---

## 3) Projection / génération audio
- **XY direct (défaut)** : \(L=x,\ R=y\) — \(k,\delta,s\) modulent fortement l’image.
- **Tangentiel (mix optionnel)** : \((x’,y’)\) pour attaques/brillance.
- **Mono‑radius (option)** : \(r=\sqrt{x^2+y^2}\) ou \(dr/dt\) → pulsations liées à \(p/q\).
- **Curvature mix (option)** : crossfade XY↔\(\kappa\) pour grain contrôlé.

---

## 4) Mapping validé — **8 potentiomètres**
| Pot | Paramètre | Loi / Plage | Rôle |
|---|---|---|---|
| **P1** | **frot** | Log 0.1 → 400 Hz | Hauteur / tempo géométrique |
| **P2** | **k (ratio)** | Réel 0.5 → 16 + **Q** (snap) | Périodicité / complexité |
| **P3** | **Aspect XY** (\(G_x/G_y\)) | Log 0.25 → 4 | Largeur/équilibre stéréo « physique » |
| **P4** | **\(\delta=d/r\)** | 0 → 2 | Spikiness / boucles |
| **P5** | **Morph épi↔hypo (s)** | −1 → +1 (continu) | Symétrie globale |
| **P6** | **Quantization ratio (Q)** | 0 → 1 | Verrouillage vers \(p/q\) simples |
| **P7** | **Teeth — profondeur** \(t\) | 0 → 1 | Richesse & saturation |
| **P8** | **Ratio‑drift** \(\Delta k\) | 0 → 0.3 (amp.), \(f_d\) fixé lent | Mouvement / morphing continu |

*Remarque : **Time‑warp** reste disponible via menu/CC si nécessaire, mais P8 est dédié au **Ratio‑drift** (validé).*

---

## 5) Anti‑alias, stabilité, niveau
- **Teeth/steps** ou **Tangentiel fort** : activer **×2 interne + LP FIR** (32–48 taps) si \(t>0.3\) ou mix tangentiel > 0.6.
- **Snap rationnel (Q)** : mélanger \(k\) réel vers \(p/q\) avec **hystérésis** ; crossfade 10–20 ms pour éviter sauts.
- **Ratio‑drift** : limiter \(\Delta k\le0.3\), \(f_d\le5\) Hz
- **DC‑block** : HPF 1ᵉʳ ordre fc≈5 Hz sur \(x,y\).
- **Normalisation RMS** post‑projection (fenêtre ~150 ms) ; softclip **tanh** sécurité à −1 dBFS.
- **Lissage potars** : EMA fc≈40 Hz ; débruitage autour des entiers/\(p/q\) (zone morte).

---

## 6) Implémentation (performances)
- **Calcul audio** : partager LUT **sin/cos** (2048–4096 pts). Évaluer \(\cos\theta,\sin\theta,\cos(k\theta),\sin(k\theta)\) à chaque échantillon (wrap strict).
- **Snap (Q)** : déterminer le \(p/q\) le plus proche (p,q≤16), interp. \(k’=(1-Q)\,k+Q\,\tfrac{p}{q}\) avec hystérésis.
- **Ratio‑drift** : appliquer \(k(t)\) lissé au contrôle‑rate (≤500 Hz).
- **Coût audio** : 4 fetch LUT + quelques multiplis/adds → faible.

---

## 7) Tests de validation (acceptation)
1. **Balayage k** : 0.5→16 (continu) avec Q={0,0.5,1} → vérifier continuité (pas de pops), niveau RMS ±1 dB.
2. **\(\delta\)** : 0→2 → vérifier montée d’harmoniques (sans alias avec ×2 auto si nécessaire).
3. **Morph s** : −1→+1 → vérifier absence de discontinuités (crossfade interne si besoin).
4. **Teeth** : \(t=0→1\), **m**∈{1,4,8,16,32} → MinBLEP/×2+LP efficaces.
5. **Ratio‑drift** : \(\Delta k\le0.3\), \(f_d\le5\) Hz → morphing sans sauts ; mesurer la fondamentale en mono‑radius.

---

## 8) Risques & contre‑mesures
| Risque | Cause | Mitigation |
|---|---|---|
| Alias aigu | Teeth élevés / dérivées | MinBLEP ou ×2+LP auto (seuils) |
| Sauts morphologiques | Changement d’ancre Farey (Q) | Hystérésis + crossfade 10–20 ms |
| Variations de niveau | Morphs k,δ,s,t | Normalisation RMS + softclip |
| DC / recentrage | Erreurs numériques | HPF 5 Hz ; wrap strict ; clamp doux |
| Zipper | Lecture directe des potars | EMA 40 Hz ; zone morte autour d’entiers |

---

## 9) Couverture des infos (vérification)
- Définition math complète (k,δ,s) ✅  
- Effets subjectifs **natifs** (k,δ,s) ✅  
- **Options** : Q (snap), Ratio‑drift (validé), Time‑warp, Teeth, Jitter, Tangentiel, Courbure ✅  
- **Projection** (XY par défaut + alternatives) ✅  
- **Mapping P1..P8** validé (P8=Ratio‑drift) ✅  
- Anti‑alias, DC‑block, normalisation, lissage ✅  
- Implémentation (LUT, snap, drift) ✅  
- Tests & risques ✅

