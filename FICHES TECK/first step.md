
---

### **Résumé de l'Architecture Système Validée**

#### **1. Architecture Générale et Rôles**

Le système est une architecture hybride à deux processeurs avec des rôles clairement définis pour maximiser la performance temps réel :

*   **ESP32-S3 (Le Cœur des Contrôles) :** Sa seule mission est d'acquérir, traiter, lisser et calculer l'état de l'ensemble des 24 entrées analogiques. Il agit comme une "passerelle de contrôle" intelligente.
*   **Daisy Seed (Le Moteur Audio) :** Sa mission est de se concentrer à 100% sur la génération et le traitement audio à 96 kHz. Elle reçoit un flux de données de paramètres parfaitement synchronisé de l'ESP32 et lui retourne son état de fonctionnement.
*   **Communication :** Le lien principal est une communication **SPI full-duplex** (bidirectionnelle simultanée). L'ESP32 envoie continuellement les 16 valeurs de paramètres à la Daisy, et pendant cette même transaction, la Daisy peut renvoyer des informations d'état (comme l'ID du synthétiseur actif) à l'ESP32.

#### **2. Responsabilités et Traitement sur l'ESP32-S3**

L'ESP32 exécute une logique de traitement sophistiquée, organisée en tâches distinctes et pilotée par un système d'exploitation temps réel (FreeRTOS).

*   **Acquisition à Double Vitesse :**
    *   **CV Inputs (8) :** Lus en très haute priorité et à haute fréquence (plusieurs kHz) via un ADC continu utilisant le DMA. Le but est de capturer les signaux avec une fidélité suffisante pour la modulation audio-fréquence.
    *   **Faders (16) :** Lus en basse priorité via un multiplexeur. Le cycle de lecture complet des 16 faders est bien plus rapide que 100 Hz (objectif ~16 ms pour le scan complet), garantissant une excellente réactivité pour l'utilisateur.

*   **Stratégies de Lissage des Signaux (Conditionnement) :**
    *   L'ESP32 est entièrement responsable du lissage de **toutes** les entrées pour fournir des données stables à la Daisy.
    *   **Lissage Différencié :** Les stratégies de lissage sont différentes et adaptées à la nature de l'entrée :
        *   **Pour les Faders :** Une stratégie plus agressive est appliquée, combinant un **filtre EMA (Moyenne Mobile Exponentielle)** pour lisser les mouvements, et une **"deadband" (zone morte)** pour éliminer le bruit et le jitter lorsque le fader est immobile.
        *   **Pour les CV Inputs :** Le lissage est minimal, voire inexistant, afin de préserver le contenu haute fréquence du signal de modulation. Un filtrage léger peut être appliqué pour éliminer le bruit DC.
    *   **Configurabilité :** Tous les paramètres de lissage (facteur EMA, taille de la deadband) seront définis au moment de la compilation via des directives de préprocesseur pour un contrôle total.

*   **Logique de Calcul des Paramètres :**
    *   **P0 à P7 (Paramètres Hybrides) :** Le mode de calcul pour ces paramètres est configurable à la compilation.
        *   **Mode Offset (Addition) :** Le calcul est une simple addition (`CV + Fader`) avec une gestion de la saturation pour ne jamais dépasser la valeur maximale.
        *   **Mode Attenuverter (Multiplication) :** Le calcul est une multiplication. La valeur du fader est mappée sur une plage de -1.0 à +1.0 (avec 0.0 au centre), permettant d'atténuer et/ou d'inverser le signal CV.
    *   **P8 à P15 (Paramètres Faders) :** Ces paramètres reflètent directement la valeur lissée des faders correspondants.

#### **3. Architecture de Communication Bidirectionnelle**

Le timing du système est dicté par une seule et unique source : l'horloge d'échantillonnage des CV sur l'ESP32.

*   **Flux ESP32 -> Daisy :** L'ESP32 envoie le paquet complet des 16 paramètres finaux à une fréquence fixe et élevée. Le déclenchement de l'envoi est **systématique** et synchronisé sur la lecture des CV, jamais sur le mouvement d'un fader. Ceci garantit un flux de données à jitter quasi nul, essentiel pour la modulation audio.

*   **Flux Daisy -> ESP32 :**
    *   La Daisy peut informer l'ESP32 du moteur de synthèse qu'elle utilise actuellement.
    *   Cette information (ex: un simple octet identifiant l'engine) est renvoyée à l'ESP32 pendant la transaction SPI initiée par ce dernier.
    *   **Adaptation Côté ESP32 :** En recevant cet ID, l'ESP32 peut adapter son comportement si nécessaire. Par exemple, pour un "Engine A", le paramètre P10 peut avoir une pleine échelle, tandis que pour un "Engine B", l'ESP32 pourrait limiter sa valeur maximale avant de l'envoyer, s'adaptant ainsi aux spécificités de chaque synthétiseur.

