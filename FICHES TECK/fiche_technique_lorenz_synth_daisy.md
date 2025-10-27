# FICHE TECHNIQUE — LORENZ (attracteur continu)

## 0) Objet
Oscillateur vectoriel basé sur l’attracteur de Lorenz. Trajectoire \((X(t),Y(t))\) issue d’un système différentiel chaotique, contrôlée par \(\rho,\sigma,\beta\) et une **vitesse** \(s\). Sortie **XY direct** par défaut. **Pas** de pot volume ni d’orientation globale. **Aucun zoom spatial Z2** (exclu pour cette fiche).

---

## 1) Modèle mathématique

### 1.1 Équations
\[
\dot X=\sigma\,(Y-X),\qquad
\dot Y=X(\rho-Z)-Y,\qquad
\dot Z=XY-\beta Z.
\]
Discrétisation par intégration **RK2 (midpoint)** à l’échantillon :
\[
\begin{aligned}
&\mathbf{X}=[X,Y,Z]^T,\quad f(\mathbf{X})=[\sigma(Y-X),\ X(\rho-Z)-Y,\ XY-\beta Z]^T,\\
&\mathbf{X}_{n+1}=\mathbf{X}_n+dt\,f\!\left(\mathbf{X}_n+\tfrac{dt}{2}\,f(\mathbf{X}_n)\right),\quad dt=\tfrac{s}{F_s}.
\end{aligned}
\]

### 1.2 Notes
- \(s\) accélère ou ralentit la dynamique (déplace le **centre de gravité spectral**).
- Pas de périodicité stricte : la **hauteur** se travaille via **projection** (tangentielle, radius) et via \(s\).

---

## 2) Paramètres — impact subjectif

### 2.1 Natifs
| Paramètre | Plage typique | Hauteur | Stéréo | Richesse spectrale | Saturation | Timbre |
|---|---:|---|---|---|---|---|
| **\(\rho\)** | 10 → 40 (centre 28) | Indéfinie | Répartition entre « ailes » (L/R) | **↑** vers zone chaotique | Pics transitoires possibles | Stable→chaotique |
| **\(\sigma\)** | 5 → 20 (centre 10) | — | Vitesse d’attache X↔Y (image plus « tendue ») | **↑** si élevé | — | Grain plus serré |
| **\(\beta\)** | 1.6 → 3.5 (≈8/3) | — | Épaisseur de l’attracteur | Variable | — | Filiforme (bas) ↔ épais (haut) |

### 2.2 Optionnels (ajouts/contrôles)
| Option | Formulation | Effet principal | Remarques |
|---|---|---|---|
| **Vitesse \(s\)** | \(dt=s/F_s\) | Déplace le spectre (ressenti « tempo/hauteur ») | Log utile (0.2→5) |
| **Damping \(\lambda\)** | \(\mathbf{X}\leftarrow (1-\lambda)\,\mathbf{X}\) par pas | Stabilise / quasi‑périodise | 0→0.1 |
| **Jitter** (faible) | Bruit LP sur \(\rho,\sigma,\beta\) | **Grain** / largeur spectrale | LP 1–3 kHz, rms≤0.2 |
| **Tangentiel** | Sortie via \((x’,y’)\) | **Attaques/HF** | Mix en post |
| **Courbure \(\kappa\)** | Mix XY↔\(\kappa\) | **Grain sifflant** | \(\epsilon\sim10^{-6}\), lisser dérivées |
| **Pitch‑assist (mono)** | Filtrage régulier de \(r=\sqrt{X^2+Y^2}\) + waveshaping léger | Pseudo‑formant | Option mono‑radius

---

## 3) Projection / génération audio
- **XY direct (défaut)** : \(L=X,\ R=Y\) — lecture claire des « ailes ».
- **Tangentiel (mix optionnel)** : \((x’,y’)\) → attaques/brillance.
- **Mono‑radius (option)** : \(r\) ou \(dr/dt\) → drone formant / pulsé (utiliser Pitch‑assist si souhaité).
- **Curvature mix (option)** : crossfade XY↔\(\kappa\) pour grain contrôlé.

---

## 4) Mapping validé — **8 potentiomètres**
| Pot | Paramètre | Loi / Plage | Rôle |
|---|---|---|---|
| **P1** | **Vitesse \(s\)** | 0.2 → 5 (log) | Déplace le spectre (tempo/hauteur perçue) |
| **P2** | **\(\rho\)** | 10 → 40 | Régime (stable ↔ chaotique) |
| **P3** | **Aspect XY** (\(G_x/G_y\)) | 0.25 → 4 (log) | Largeur/équilibre stéréo « physique » |
| **P4** | **\(\sigma\)** | 5 → 20 | Tension/attache X↔Y |
| **P5** | **\(\beta\)** | 1.6 → 3.5 | Épaisseur/structure de l’attracteur |
| **P6** | **Damping \(\lambda\)** | 0 → 0.1 | Stabilisation, adoucit le chaos |
| **P7** | **Jitter (LP)** | 0 → 0.2 (rms) | Grain / largeur spectrale |
| **P8** | **Tangentiel mix** | 0 (XY) → 1 (x’,y’) | Brillance/attaque |

---

## 5) Anti‑alias, stabilité, niveau
- **Sur‑échantillonnage** : activer **×2 + LP FIR** (32–48 taps) si **Tangentiel mix** > 0.6 ou **Jitter** > 0.1.
- **Clamp doux des états** : \(|X|,|Y|,|Z|\lesssim 50\) via **tanh** pour éviter envolées numériques.
- **DC‑block** : HPF 1ᵉʳ ordre fc≈5 Hz sur \(X,Y\).
- **Normalisation RMS** post‑projection (fenêtre ~150 ms) ; softclip **tanh** sécurité à −1 dBFS.
- **Lissage potars** : EMA fc≈40 Hz ; \(\rho,\sigma,\beta\) lissés pour éviter sauts.

---

## 6) Implémentation (performances)
- **Intégration RK2** par échantillon (formule ci‑dessus). **RK4** possible si CPU le permet (meilleure stabilité).
- **Pas de phase \(\theta\)** : l’animation temporelle vient de l’intégration elle‑même.
- **Coût audio** : ~12–18 multiplications + additions par échantillon (selon RK2/RK4) + post‑traitements (HPF/normalisation).

---

## 7) Tests de validation (acceptation)
1. **Balayage \(\rho\)** : 10→40 à \(s=1\) — vérifier transition stable→chaotique sans oscillations numériques.
2. **Vitesse \(s\)** : 0.2→5 — mesurer déplacement du barycentre spectral ; absence de rupture.
3. **Damping** : 0→0.1 — vérifier réduction du chaos (spectre se resserre) sans extinction brutale.
4. **Jitter** : 0→0.2 rms — vérifier « grain » sans alias (×2 auto si >0.1).
5. **Tangentiel mix** : 0→1 — contrôle de la brillance sans clipping (softclip protège).

---

## 8) Risques & contre‑mesures
| Risque | Cause | Mitigation |
|---|---|---|
| Instabilité numérique | Pas trop grand / états non bornés | **RK2/RK4** + clamp tanh, \(dt=s/F_s\) borne |
| Alias en aigu | Tangentiel fort / jitter élevé | **×2 + LP FIR** auto au‑delà des seuils |
| DC / dérive lente | Déséquilibres X,Y | **HPF 5 Hz** + normalisation |
| Variations de niveau | Changements \(\rho,\sigma,\beta,s\) | **Normalisation RMS** + softclip |
| Zipper | Lecture directe des potars | **EMA 40 Hz** ; crossfade si nécessaire |

---

## 9) Couverture des infos (vérification)
- Définition math complète (eq. + RK2, dt) ✅  
- Effets subjectifs **natifs** (\(\rho,\sigma,\beta\)) ✅  
- **Options** : vitesse \(s\), Damping, Jitter, Tangentiel, Courbure, Pitch‑assist (mono) ✅  
- **Projection** (XY par défaut + alternatives) ✅  
- **Mapping P1..P8** validé (sans orientation ni volume) ✅  
- Anti‑alias, DC‑block, normalisation, lissage ✅  
- Implémentation & coût ✅  
- Tests & risques ✅

