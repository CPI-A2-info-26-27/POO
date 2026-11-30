#ifndef BUTTONS_CPP
#define BUTTONS_CPP

// Les boutons "logiques" d'une console.
// Les scènes ne connaissent que ça : elles ne savent pas si le joueur a appuyé
// sur une touche du clavier ou cliqué sur le bouton dessiné à l'écran.
// X et Y n'existent que sur la DS et la Switch.
enum class Button { Up, Down, Left, Right, A, B, X, Y, Start, Select };

#endif
