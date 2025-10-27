# FICHE TECHNIQUE — SUPERFORMULA (Gielis)

## 0) Objet
Oscillateur vectoriel basé sur la Superformula. La trajectoire paramétrique \((x(t),y(t))\) est contrôlée par **m, n1, n2, n3** et sculpte fortement le timbre (pétales/lobes). Sortie **XY direct** par défaut. **Pas** de pot volume ni d’orientation globale.

---

## 1) Modèle mathématique

### 1.1 Définition
\[
r(\theta)=\Big(\,\big|\tfrac{\cos(\tfrac{m\theta}{4})}{a}\big|^{n_2}+\big|\tfrac{\sin(\tfrac{m\theta}{4})}{b}\big|^{n_3}\,\Big)^{-\tfrac{1}{n_1}},\quad m\in\mathbb{R},\ n_1,n_2,n_3>0
\]
\[
x(\theta)=r(\theta)\cos\theta,\qquad y(\theta)=r(\theta)\sin\theta
\]
Accumulateur de phase : \(\theta[n{+}1]=\theta[n]+2\pi\,\dfrac{f_\text{rot}}{F_s}\), wrap \(2\pi\).

### 1.2 Notes
- Pour éviter les redondances avec **Aspect XY** global, on fixe par défaut **a=b=1** (anisotropie optionnelle).
- **m entier** ≈ nombre de lobes (m pair → symétries stables ; m impair → alternances décentrées). **m non entier** : morphing continu entre topologies (à lisser).
- **Périodicité** géométrique dépend de **m** : en mono-radius, la fondamentale perçue suit approximativement \(f_\text{rot}\times m\).

---

## 2) Paramètres — impact subjectif

### 2.1 Natifs
| Paramètre | Plage recommandée | Hauteur | Stéréo | Richesse spectrale | Saturation | Timbre |
|---|---:|---|---|---|---|---|
| **m** (pétales) | entier 1→24 (balayage continu possible) | Multiplie la périodicité (mono) | Alternances L/R plus fréquentes (m↑) | ↑ (détails par tour) | Pics locaux si m élevé | Contrôle « pétales/étoiles » |
| **n1** (acuité globale) | 0.3→16 (log) | — | Rééquilibrage énergie dans la trace | **↑** quand n1↑ (bords nets) | **↑** (angles durs) | Doux→anguleux |
| **n2** (acuité cos) | 0.3→16 (log) | — | Influence quadrants cos | **↑** si fort | **↑** locale | Asymétries pétales |
| **n3** (acuité sin) | 0.3→16 (log) | — | Influence quadrants sin | **↑** si fort | **↑** locale | Asymétries pétales |

### 2.2 Optionnels (ajouts mathématiques)
| Option | Formulation | Effet principal | Remarques |
|---|---|---|---|
| **Teeth (crénelage radial)** | \(r_t=r(1+t\,S(m_t\,\theta))\), \(S\)=saw/step **band‑limited** | **↑ richesse**, **↑ saturation** | MinBLEP ou ×2+LP ; m_t entier 1→32 |
| **Time‑warp (vitesse angulaire non uniforme)** | \(\theta\leftarrow \theta+\alpha W(k\theta)\), \(\mathbb{E}[W]=0\) | Mouvement/micro‑FM, met en avant des lobes | Conserver moyenne de \(d\theta/dt\) |
| **Jitter (sur r ou \theta)** | Bruit LP 1–3 kHz : \(\theta\!\leftarrow\!\theta+\eta\), \(r\!\leftarrow\!r(1+\eta)\) | **Grain**, largeur spectrale | Limiter rms≤0.3, filtrer |
| **Skew(m)** (déformation locale de m) | \(m(\theta)=m_0[1+s\sin\theta]\) | Pétales « respirants » | s petit (≤0.5) pour stabilité |
| **Anisotropie a≠b** | \(a,b\neq1\) (faibles écarts) | Bascule d’énergie X/Y | Redondant avec Aspect XY |
| **Tangentiel** | Sortie via \((x’,y’)\) | **Attaque/HF** | À doser ; booste aigus |
| **Courbure \(\kappa\)** | Mix XY↔\(\kappa\) | **Grain** | \(\epsilon\sim10^{-6}\), lisser dérivées |
| **Pitch‑lock** (mono) | \(f_\text{rot}\leftarrow f_\text{rot}\cdot \tfrac{m_\text{ref}}{m}\) | Stabilise la « note » quand m bouge | Utile en mode mono‑radius |

---

## 3) Projection / génération audio

- **XY direct (défaut)** : \(L=x,\ R=y\) — lecture claire des lobes/stéréophonie.
- **Tangentiel (mix optionnel)** : \((x’,y’)\) pour attaques/brillance.
- **Mono‑radius (option)** : \(r\) ou \(dr/dt\) pour textures formantes ; **Pitch‑lock** possible.
- **Curvature mix (option)** : crossfade XY↔\(\kappa\) (grain contrôlé).

---

## 4) Mapping validé — **8 potentiomètres**
| Pot | Paramètre | Loi / Plage | Rôle |
|---|---|---|---|
| **P1** | **frot** | Log 0.1 → 400 Hz | Hauteur / vitesse de parcours |
| **P2** | **m** | Entier 1 → 24 (lissé) | Pétales/lobes (timbre, stéréo, pitch mono) |
| **P3** | **Aspect XY** (ratio \(G_x/G_y\)) | Log 0.25 → 4 | Largeur/équilibre stéréo « physique » |
| **P4** | **n1** | Log 0.3 → 16 | Acuité globale (richesse/sat) |
| **P5** | **n2** | Log 0.3 → 16 | Asymétries/brillance (cos) |
| **P6** | **n3** | Log 0.3 → 16 | Asymétries/brillance (sin) |
| **P7** | **Teeth — profondeur** \(t\) | 0 → 1 | Richesse & saturation forte |
| **P8** | **Time‑warp** \(\alpha\) | 0 → 0.5 | Mouvement / micro‑FM |

*Variante : P8 = **Skew(m)** \(s\) si l’effet « pétales respirants » est prioritaire ; laisser Time‑warp accessible via menu/CC.*

---

## 5) Anti‑alias, stabilité, niveau

- **Teeth/steps** : **MinBLEP** ou **×2 interne + LP FIR** (32–48 taps) si \(t>0.3\) ou **Tangentiel mix** > 0.6.
- **Jitter** : bruit LP 1–3 kHz ; clamp rms ≤ 0.3.
- **m non entier** : lisser m et crossfader 10–20 ms entre tables pour éviter sauts.
- **DC‑block** : HPF 1ᵉʳ ordre fc≈5 Hz sur \(x,y\).
- **Normalisation RMS** post‑projection (fenêtre ~150 ms) ; softclip **tanh** sécurité à −1 dBFS.
- **Lissage potars** : EMA fc≈40 Hz.

---

## 6) Implémentation (performances)

- **Tables** : LUT sin/cos 2048–4096 pts ; **table r(\theta)** 2048–4096 pts.
- **Régénération r(\theta)** : au **taux contrôle** (100–500 Hz) lorsque **m, n1, n2, n3, t, \alpha** changent ; interpolation 4‑points.
- **Exponentiations** : calcul au contrôle‑rate ; optimisation via `exp2f(n*log2f(x))` ou LUT.
- **Pitch‑lock** (option mono) : appliquer le correctif de \(f_\text{rot}\) **après** lissage de m.
- **Coût audio** : 2 fetch LUT sin/cos + 1 fetch LUT r + multiplications ; faible.

---

## 7) Tests de validation (acceptation)

1. **Balayage m** : 1→24 (lissé), vérifier continuité (pas de pops), niveau RMS ±1 dB.  
2. **n1/n2/n3** : 0.3→16 (log), contrôler absence d’alias (avec ×2 auto si nécessaire).  
3. **Teeth** : \(t=0→1\), \(m_t\in\{1,4,8,16,32\}\), vérifier propreté (MinBLEP/×2+LP).  
4. **Time‑warp** : \(\alpha=0→0.5\), valider conservation de la hauteur moyenne (mono‑radius).  
5. **Pitch‑lock (option)** : varier m tout en mesurant la fondamentale en mono ; erreur < 5 cents.

---

## 8) Risques & contre‑mesures

| Risque | Cause | Mitigation |
|---|---|---|
| Alias aigu | Teeth élevés / dérivées | MinBLEP ou ×2+LP auto (seuils) |
| Sauts morphologiques | m change trop vite / franchit entiers | Lissage + crossfade table 10–20 ms |
| Variations de niveau | Morphs m,n1–3,t,\alpha | Normalisation RMS + softclip |
| DC / recentrage | Erreurs numériques / anisotropie forte | HPF 5 Hz ; clamp des extrêmes |
| Zipper | Lecture directe des potars | EMA 40 Hz ; hystérésis de re‑table |

---

## 9) Couverture des infos (vérification)
- Définition math complète ✅  
- Effets subjectifs **natifs** (m,n1,n2,n3) ✅  
- **Options** : Teeth, Time‑warp, Jitter, Skew(m), anisotropie, Tangentiel, Courbure, Pitch‑lock ✅  
- **Projection** (XY par défaut + alternatives) ✅  
- **Mapping P1..P8** validé (sans orientation ni volume) ✅  
- Anti‑alias, DC‑block, normalisation, lissage ✅  
- Implémentation (tables, régénération, pow‑cost) ✅  
- Tests & risques ✅

