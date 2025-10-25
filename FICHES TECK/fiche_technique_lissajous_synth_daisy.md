# FICHE TECHNIQUE — LISSAJOUS

## 0) Objet
Oscillateur vectoriel Lissajous. Trajectoire \((x(t),y(t))\) issue de deux sinusoïdes à rapports de fréquences \(\alpha/\beta\) et déphasage \(\Delta\phi\). Sortie **XY direct** par défaut. **Pas** de pot volume ni d’orientation globale.

---

## 1) Modèle mathématique

### 1.1 Définition
\[
\begin{aligned}
x(t)&=A\,\sin(\alpha\,\theta+\phi_x),\\
y(t)&=B\,\sin(\beta\,\theta+\phi_y),\\
\theta[n{+}1]&=\theta[n]+2\pi\,\frac{f_\text{rot}}{F_s}\quad(\text{wrap }2\pi)
\end{aligned}
\]
Paramètres audio : **\(f_\text{rot}\)**, **\(\alpha\)**, **\(\beta\)**, **\(\Delta\phi=\phi_x-\phi_y\)**. On prend par défaut **\(A=B=1\)** (l’anisotropie passe par **Aspect XY** global).

### 1.2 Périodicité
- Figure **fermée** si \(\alpha/\beta=p/q\) rationnel réduit (période = LCM des périodes partielles).
- Figure **dense** si \(\alpha/\beta\) irrationnel (ou proche) → texture chorale/quasi‑périodique.

---

## 2) Paramètres — impact subjectif

### 2.1 Natifs
| Paramètre | Plage recommandée | Hauteur | Stéréo | Richesse spectrale | Saturation | Timbre |
|---|---:|---|---|---|---|---|
| **\(\alpha\)** (facteur X) | Entier 1→16 (lissé) | Modifie la période géométrique | Cadence de variations à gauche (L) | ↑ si \(\alpha\)↑ (plus de détails X) | — | Architecture X |
| **\(\beta\)** (facteur Y) | Entier 1→16 (lissé) | Idem | Cadence à droite (R) | ↑ si \(\beta\)↑ | — | Architecture Y |
| **\(\Delta\phi=\phi_x-\phi_y\)** | 0→\(\pi\) | — | **Clé stéréo** : 0→lignes ; \(\pi/2\)→cercle plein | Modérée | — | Contrôle des nœuds/antinœuds |

*Remarque : la **hauteur perçue** est peu définie en XY direct ; elle devient plus lisible en **mono‑radius** ou **tangentielle**.*

### 2.2 Optionnels (ajouts/contrôles)
| Option | Formulation | Effet principal | Remarques |
|---|---|---|---|
| **Detune fin** | \(\beta\leftarrow \beta_0+\delta\), \(\delta\in[-0.05,0.05]\) | Épaisseur/battements (**richesse**) | Lissé ; agit comme un chœur |
| **Quantization ratio (Q)** | Snap doux de \(\alpha/\beta\) vers rationnels simples (Farey p,q≤8) | Stabilise figures (musical) | Intensité \(Q\in[0,1]\) |
| **Time‑warp** | \(\theta\leftarrow\theta+\alpha_w\sin(k\theta)\), \(\mathbb{E}=0\) | Mouvement/micro‑FM | Conserver moyenne de \(d\theta/dt\) |
| **Jitter phase** | Bruit LP sur \(\theta\) ou \(\phi_x,\phi_y\) | **Grain**, largeur spectrale | LP 1–3 kHz, rms≤0.3 |
| **Tangentiel** | Sortie \((x’,y’)\) | **Attaque/HF** | À doser ; booste aigus |
| **Courbure \(\kappa\)** | Mix XY↔\(\kappa\) | **Grain** sifflant | \(\epsilon\sim10^{-6}\), lisser dérivées |
| **Teeth (phase‑step)** | \(\theta\leftarrow\theta+t\,\mathrm{step}(m\theta)\) **band‑limited** | Métallique / sous‑périodes | MinBLEP ou ×2+LP requis |

---

## 3) Projection / génération audio
- **XY direct (défaut)** : \(L=x,\ R=y\) — \(\Delta\phi\) sculpte l’image.
- **Tangentiel (mix optionnel)** : \((x’,y’)\) → attaques/brillance, sensible à \(\alpha,\beta\).
- **Mono‑radius (option)** : \(r=\sqrt{x^2+y^2}\) ou \(dr/dt\) → pulsations liées à la fermeture.
- **Curvature mix (option)** : crossfade XY↔\(\kappa\) pour grain contrôlé.

---

## 4) Mapping validé — **8 potentiomètres**
| Pot | Paramètre | Loi / Plage | Rôle |
|---|---|---|---|
| **P1** | **frot** | Log 0.1 → 400 Hz | Vitesse globale (ressenti « pitch/tempo ») |
| **P2** | **\(\alpha\)** | Entier 1 → 16 (lissé) | Complexité X |
| **P3** | **Aspect XY** (\(G_x/G_y\)) | Log 0.25 → 4 | Largeur/équilibre stéréo « physique » |
| **P4** | **\(\beta\)** | Entier 1 → 16 (lissé) | Complexité Y |
| **P5** | **\(\Delta\phi\)** | 0 → \(\pi\) | Image stéréo : lignes ↔ cercle |
| **P6** | **Detune fin** \(\delta\) | −0.05 → +0.05 | Épaisseur/battements |
| **P7** | **Quantization ratio (Q)** | 0 → 1 | Verrouillage vers ratios simples |
| **P8** | **Tangentiel mix** | 0 (XY) → 1 (x’,y’) | Brillance/attaque |

*Variante : P8 = **Time‑warp** si l’usage tangentiel n’est pas prioritaire.*

---

## 5) Anti‑alias, stabilité, niveau
- **XY sinus** : pas d’oversampling nécessaire. Activer **×2 + LP FIR (32–48 taps)** uniquement si **Teeth** actif ou **Tangentiel mix** > 0.6.
- **Quantization ratio** : grille Farey p,q≤8 ; interpolation continue \(r’=(1-Q)\,r+Q\,\frac{p}{q}\). Crossfade 10–20 ms si changement d’ancres (p,q) pour éviter les « sauts ».
- **Entiers lissés** (\(\alpha,\beta\)) : lissage + crossfade 10–20 ms entre états.
- **DC‑block** : HPF 1ᵉʳ ordre fc≈5 Hz sur \(x,y\).
- **Normalisation RMS** post‑projection (fenêtre ~150 ms) ; softclip **tanh** sécurité à −1 dBFS.
- **Lissage potars** : EMA fc≈40 Hz.

---

## 6) Implémentation (performances)
- **Deux NCO** :
  \(\Phi_x\leftarrow\Phi_x+2\pi\,\alpha\,\tfrac{f_\text{rot}}{F_s}\), \(\Phi_y\leftarrow\Phi_y+2\pi\,\beta\,\tfrac{f_\text{rot}}{F_s}\) ;
  \(x=\sin(\Phi_x+\phi_x)\), \(y=\sin(\Phi_y+\phi_y)\).
- **Quantization ratio (Q)** : calculer le rationnel cible \(p/q\) le plus proche de \(\alpha/\beta\) (p,q≤8) ; mélanger selon \(Q\).
- **Detune fin** : appliquer \(\delta\) après quantization ; lissé (EMA).
- **Coût audio** : 2 sinusoïdes + additions → très faible.

---

## 7) Tests de validation (acceptation)
1. **Balayage \(\Delta\phi\)** : 0→\(\pi\) → vérifier continuité, image stéréo prévisible.
2. **\(\alpha,\beta\)** : pas à pas 1→16 (lissés) → absence de pops (crossfade OK).
3. **Q** : 0→1 → la figure se verrouille proprement sur rationnels simples ; pas d’à‑coups.
4. **Detune** : \(\delta\) ±0.05 → battements audibles, pas d’alias.
5. **Tangentiel mix** : 0→1 → contrôle de la brillance sans clipping (softclip protège).

---

## 8) Risques & contre‑mesures
| Risque | Cause | Mitigation |
|---|---|---|
| Alias | Teeth actif / tangentiel extrême | ×2 + LP FIR auto si seuils franchis |
| Sauts de figure | Changement d’ancre Farey (Q) | Crossfade 10–20 ms ; hystérésis |
| Zipper | Lecture directe des potars | EMA 40 Hz ; lissage des entiers |
| DC | Dérive de phase/offset | HPF 5 Hz sur \(x,y\) |
| Variations de niveau | Morphs multiples | Normalisation RMS + softclip |

---

## 9) Couverture des infos (vérification)
- Définition math complète ✅
- Effets subjectifs **natifs** (\(\alpha,\beta,\Delta\phi\)) ✅
- **Options** : Detune, Q (snap), Time‑warp, Jitter, Tangentiel, Courbure, Teeth ✅
- **Projection** (XY par défaut + alternatives) ✅
- **Mapping P1..P8** validé (sans orientation ni volume) ✅
- Anti‑alias, DC‑block, normalisation, lissage ✅
- Implémentation (NCO, Q, detune) ✅
- Tests & risques ✅

