# FICHE TECHNIQUE — SUPERELLIPSE (Lamé)

## 0) Objet
Oscillateur vectoriel basé sur la superellipse. Génère une trajectoire paramétrique \((x(t),y(t))\) dont la morphologie (contrôlée par **n**) sculpte le timbre. Sortie **XY direct** par défaut. **Pas** de pot volume ni d’orientation globale.

---

## 1) Modèle mathématique

### 1.1 Définition
\[
r(\theta)=\Big(\,|\cos\theta|^{\tfrac{2}{n}}+|\sin\theta|^{\tfrac{2}{n}}\,\Big)^{-1/2},\quad n>0
\]
\[
x(\theta)=r(\theta)\cos\theta,\qquad y(\theta)=r(\theta)\sin\theta
\]
Accumulateur de phase : \(\theta[n{+}1]=\theta[n]+2\pi\,\dfrac{f_\text{rot}}{F_s}\), wrap \(2\pi\).

### 1.2 Notes
- \(n=2\) → cercle (doux) ; \(n\to\infty\) → carré (coins durs) ; \(0<n<2\) → formes “étoile/concave”.
- **Périodicité** géométrique fixe (période \(2\pi\)) : la **hauteur** est directement liée à \(f_\text{rot}\).

---

## 2) Paramètres — impact subjectif

### 2.1 Natifs
| Paramètre | Plage recommandée | Hauteur | Stéréo | Richesse spectrale | Saturation | Timbre |
|---|---:|---|---|---|---|---|
| **n** (Lamé) | 0.3 → 16 (log) | n/a | Modifie répartition XY via coins | ↑ quand n↑ | ↑ (pentes/cassures) | Continu “rond→carré/étoile” |

*(L’anisotropie géométrique \(a\neq b\) d’une superellipse standard est couverte par l’**Aspect XY** global, pas traité ici comme paramètre natif.)*

### 2.2 Optionnels (ajouts mathématiques)
| Option | Formulation | Effet principal | Remarques |
|---|---|---|---|
| **Teeth (crénelage radial)** | \(r_t(\theta)=r(\theta)\,[1+t\,S(m\theta)]\) ; \(S\)=saw/step **band-limited** | **↑ richesse**, **↑ saturation** (formants métalliques) | MinBLEP conseillé ; éviter alias |
| **Time-warp (vitesse angulaire non uniforme)** | \(\theta\leftarrow \theta+\alpha W(k\theta)\), \(\mathbb{E}[W]=0\) | Mouvement/micro-FM ; **↑ brillance** | Conserver moyenne de \(d\theta/dt\) |
| **Jitter (bruit sur \(r\) ou \(\theta\))** | \(\theta\!\leftarrow\!\theta+\eta_\theta\), \(r\!\leftarrow\!r(1+\eta_r)\) ; \(\eta\) bruit LP 1–3 kHz | **Grain**, largeur spectrale | Filtrer le bruit ; limiter 0.3 rms |
| **Aniso-expo** | \(r=(|\cos\theta|^{2/n_x}+|\sin\theta|^{2/n_y})^{-\tfrac12}\) | Timbre “rect/diamant” | Option avancée ; coûte un 2ᵉ expo |
| **Tangentiel** | Sortie basée sur \(x'=x[n]-x[n-1]\), \(y'\) | **Attaque/HF** | À doser ; booste les aigus |
| **Courbure \(\kappa\)** | \(\displaystyle\kappa=\frac{x'y''-y'x''}{(x'^2+y'^2+\epsilon)^{3/2}}\) | **Grain sifflant** | \(\epsilon\sim10^{-6}\) ; lisser \(x',y'\) |

---

## 3) Projection / génération audio

### 3.1 Modes de base
- **XY direct (défaut)** : \(L=x,\ R=y\). Image “oscillo”, timbre fidèle à la géométrie.
- **Tangentiel (mix optionnel)** : \(L=x',\ R=y'\) (plus brillant/attaquant).
- **Mono-radius (option)** : \(r\) ou \(dr/dt\) (textures pulsées).
- **Curvature mix (option)** : crossfade XY↔\(\kappa\) (grain contrôlé).

*(Orientation globale supprimée sur demande.)*

---

## 4) Mapping validé — **8 potentiomètres**
| Pot | Paramètre | Loi / Plage | Rôle |
|---|---|---|---|
| **P1** | **frot** | Log 0.1 → 400 Hz | Hauteur / vitesse de parcours |
| **P2** | **n** | Log 0.3 → 16 | Morphologie (rond→carré/étoile) |
| **P3** | **Aspect XY** (ratio \(G_x/G_y\)) | Log 0.25 → 4 | Largeur/équilibre stéréo “physique” |
| **P4** | **Teeth — profondeur** \(t\) | 0 → 1 | Richesse & saturation |
| **P5** | **Teeth — densité** \(m\) | Entier 1 → 32 | Position/espacement des formants |
| **P6** | **Time-warp** \(\alpha\) | 0 → 0.5 | Mouvement / micro-FM |
| **P7** | **Jitter** (rms, LP 1–3 kHz) | 0 → 0.3 | Grain / largeur spectrale |
| **P8** | **Tangentiel mix** | 0 (XY) → 1 (x’,y’) | Brillance / attaque |

---

## 5) Anti-alias, stabilité, niveau

- **Teeth / steps** : appliquer **MinBLEP** ou activer **×2** interne + **LP FIR** (32–48 taps) si \(t>0.3\) ou **Tangentiel mix** > 0.6.
- **Jitter** : bruit **bande-limitée** (LP 1–3 kHz) ; clamp rms ≤ 0.3.
- **DC-block** : HPF 1ᵉʳ ordre fc≈5 Hz sur \(x,y\).
- **Normalisation RMS** post-projection (fenêtre 150 ms) pour constance de niveau perçu ; softclip **tanh** sécurité à −1 dBFS.
- **Lissage potars** : EMA fc≈40 Hz (antizipper).

---

## 6) Implémentation (performances)

- **Tables** : LUT sin/cos 2048–4096 pts ; **table \(r(\theta)\)** 2048–4096 pts.
- **Régénération** \(r(\theta)\)**:** à **taux contrôle** (100–500 Hz) quand \(n,t,m,\alpha\) changent ; interpolation 4-points.
- **Exponentiations** : calculer au contrôle-rate ; au besoin approx `exp2f(g*log2f(x))` ou LUT.
- **Coût audio** : par échantillon, 2 fetch LUT sin/cos + 1 fetch LUT r + quelques multiplications.

---

## 7) Tests de validation (acceptation)

1. **Plage n** : balayer 0.3→16 à \(f_\text{rot}=2\) Hz, vérifier absence de pops, niveau RMS ±1 dB.  
2. **Teeth** : \(t=0→1\), \(m=\{1,4,8,16,32\}\), vérifier pas d’alias audible avec ×2+LP armé selon seuil.  
3. **Time-warp** : \(\alpha=0→0.5\), vérifier conservation de la hauteur moyenne (mesure fondamentale en mono-radius).  
4. **Jitter** : rms 0→0.3, contrôler SNR, absence de DC.  
5. **Tangentiel mix** : 0→1, vérifier tilt HF (compensation éventuelle −3 dB/oct >10 kHz).

---

## 8) Risques & contre-mesures

| Risque | Cause | Mitigation |
|---|---|---|
| Alias aigu | Teeth élevés / dérivées | MinBLEP ou ×2+LP auto (seuils ci-dessus) |
| Variations de niveau | Morphs \(n,t,m,\alpha\) | Normalisation RMS + softclip |
| DC / recentrage | Jitter ou erreurs de table | HPF 5 Hz + wrap strict \(2\pi\) |
| Zipper | Lecture directe des potars | EMA 40 Hz + hystérésis de re-table |
| Instabilité \(\kappa\) | Dénominateur faible | \(\epsilon=10^{-6}\), pré-lissage \(x',y'\) |

---

## 9) Couverture des infos (vérification)
- Définition math complète ✅  
- Effets subjectifs **natif** (n) ✅  
- **Options** : Teeth, Time-warp, Jitter, Aniso-expo, Tangentiel, Courbure ✅  
- **Projection** (XY par défaut + alternatives) ✅  
- **Mapping P1..P8** validé (sans orientation ni volume) ✅  
- Anti-alias, DC-block, normalisation, lissage ✅  
- Implémentation (tables, régénération, coût) ✅  
- Tests & risques ✅

