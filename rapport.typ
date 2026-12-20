#let IMAGE_BOX_MAX_WIDTH = 120pt
#let IMAGE_BOX_MAX_HEIGHT = 50pt

#set document(author: "Adnan FAIZE", title: "Rapport Projet")
#set par(justify: true, leading: 0.52em);

#set heading(numbering: "1.1")
#show heading: it => {
  if it.numbering != none {
    numbering(it.numbering, ..counter(heading).at(it.location()))
    h(1em)
    it.body
  } else {
    it.body
  }
  v(0.5em)
}

#set page(
  numbering: "1",
  number-align: center,
  header: context {
    let page-number = counter(page).get().at(0)
    if page-number > 1 {
      align(end)[
        #text(size: 12pt, weight: "regular")[Rapport Projet Raytracing]
      ]
    }
  },
  footer: context {
    let page-number = counter(page).get().at(0) - 1
    if page-number > 0 {
      line(length: 100%, stroke: 0.5pt)
      v(-2pt)
      text(size: 12pt, weight: "regular")[
        HAI719I
        #h(1fr)
        #page-number / #(counter(page).final().at(0) - 1)
        #h(1fr)
        2026-2027
      ]
    }
  },
)

#block[
  #box(height: IMAGE_BOX_MAX_WIDTH, width: IMAGE_BOX_MAX_WIDTH)[
    #align(start + horizon)[
      #image("res/UM.svg")
    ]
  ]
  #h(1fr)
  #box(height: IMAGE_BOX_MAX_WIDTH, width: IMAGE_BOX_MAX_WIDTH)[
    #align(center + horizon)[
      #image("res/FdS.png")
    ]
  ]
  #h(1fr)
  #box(height: IMAGE_BOX_MAX_WIDTH, width: IMAGE_BOX_MAX_WIDTH)[
    #align(end + horizon)[
      #image("res/DI.png")
    ]
  ]
]

#v(1fr)

#align(center + horizon)[
  #text(size: 14pt, tracking: 2pt)[
    #smallcaps[
      HAI719I -- Programmation 3D
    ]
  ]
  #line(length: 100%, stroke: 0.5pt)
  #text(size: 20pt, weight: "bold")[Rapport Projet Raytracing]
  #line(length: 100%, stroke: 0.5pt)
]

#align(center + horizon)[
  Adnan FAIZE
]

#v(1fr)

#align(center + bottom)[
  Année 1 Master Informatique parcours IMAGINE
  #linebreak()
  2026 -- 2027
]

#pagebreak()

= Rendus du projet

Ces rendus sont composés par une skybox, un sol avec une texture de tissu à carreaux, une boule en métal à gauche, une boule émissive à droite et une "boule de Noël".

La boule de Noël est composée par deux sphères : l'extérieure avec un indice de réfraction de $1.5$ et l'intérieure avec un indice de réfraction de $frac(1, 1.5)$ pour simuler le retour dans l'air. À l'intérieur se trouve le maillage du rond point donut saucisse (fait sur blender) avec un matériel matte rouge.

== Path Tracing

Ce rendu a été fait avec le Path Tracing, et optimisé par BVH. Il possède $1000$ rayons par pixels et $16$ rebonds maximum. L'angle focal se trouve à $0.6degree$ et la densité de brouillard est à $0.02$.

#figure(image("out.png", width: 80%))

== Ray tracing

Ce rendu a été fait avec le Ray Tracing, et optimisé par BVH. Il possède $5$ rayons par pixels et $16$ rebonds maximum. L'angle focal se trouve à $0.6degree$ et la densité de brouillard est à $0.12$.

(Désolé, le rendu est foireux, j'ai eu un problème avec la lumière)

#figure(image("out2.png", width: 80%))

= Bounties

#table(
    columns: (auto, auto, auto),
    inset: 10pt,
    table.header(
        [*Implémenté*], [*Partiellement Implémenté*], [*Non implémenté*],
    ),
    [ // Implémenté
        - Brouillard Atmosphérique
        - Ombres douces
        - Matrices modèles
        - Antialiassage par superéchantillonage
        - Profondeur de champ
        - Skybox
        - BVH + SAH
        - Path tracing
    ],
    [ // Partiellement Implémenté
        - Sources surfaciques
        - Filtrage de textures
    ],
    [ // Non implémenté
        - Animation et flou de mouvement
        - Photon mapping
        - Volumes participatifs
    ]
)

= Ce qui marche
- Lancer de rayons
- Primitives de base (`primitive.h`, `sphere.h` et `square.h`)
- Maillages (`mesh_primitive.h`)
- Matrices modèles
- Matériaux (`material.h`, `lambertian.h`)
- Réflexion (`metal.h`)
- Réfraction (`dielectric.h`)
- Textures (`texture.h`)
- KD-Tree
- Brouillard
- Ombres douces
- Profondeur de champ
- Skybox
- BVH + SAH
- Path Tracing (le livre _Ray Tracing in One Weekend_ implémente de base un moteur de rendu par path tracing au lieu de ray tracing, donc je me suis rendu compte au long du projet qu je l'avais déjà implémenté)

= Ce qui ne marche pas
- Si la profondeur de champ est désactivée (`defocus_angle = 0`), le superéchantillonage ne fonctionne pas.
- Le brouillard n'affecte pas la skybox
- Quant aux sources surfaciques, l'élairage spot n'a pas été implémenté.

= Remarques
Étant donné de la lenteur du rendu, le raytraing a été paralléllisé sur le CPU avec _OpenMP_.

Avec le Ray tracing (`samples_per_pixel = 5`, `max_depth = 4`), le KD-Tree rend le rendu 2 fois plus rapide (\~22.5s contre \~44.0s). Le BVH avec ou sans SAH restent à peu près pareils au KD-Tree dans ce cas (\~22.6s).

= Sites et ressources externes

J'ai suivi les explications des livres _Ray Tracing in One Weekend_ et _Ray Tracing The Next Week_, disponibles sur les sites respectifs :
- #link("https://raytracing.github.io/books/RayTracingInOneWeekend.html")
- #link("https://raytracing.github.io/books/RayTracingTheNextWeek.html")

Les textures diffuse et la skybox viennent de _Polyhaven_ :
- *Skybox :* #link("https://polyhaven.com/a/cowboy_town_saloon")
- *Tissu en échéquier :* #link("https://polyhaven.com/a/gingham_check")
- *Terre :* #link("https://polyhaven.com/a/brown_mud_leaves_01")
- *Neige :* #link("https://polyhaven.com/a/snow_02")

= Usage des IAg
L'IA générative Gémini (#link("https://gemini.google.com")) m'a aidé à écrire le code pour lire les images `.hdr` pour la skybox (`hdri.h`).

Je me suis aussi servi de Gémini pour vérifier si j'avais bien compris et implémenté certaines fonctionnalités.

C'est Gémini qui m'a donné l'astuce d'utiliser _OpenMP_ pour parallélliser et ainsi accélérer mes rendus.

= Rendus du projet pendant le développement

#grid(
    columns: (1fr, 1fr),
    gutter: 8pt,
    image("res/old1.png"),
    image("res/old2.png"),
    image("res/old3.png"),
    image("res/old4.png"),
    image("res/old5.png"),
    image("res/old6.png"),
    image("res/old7.png"),
    image("res/old8.png"),
    grid.cell(colspan: 2)[#image("res/old9.png")]
)
