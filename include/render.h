#ifndef ARKANOID_RENDER_H
#define ARKANOID_RENDER_H

#include "game.h"

/* ===========================================================================
 *  Arkanoid - szines terminalos megjelenites
 * ---------------------------------------------------------------------------
 *  A jatekteret ANSI escape szekvenciakkal rajzoljuk ki: a kepernyo
 *  torlese, a kurzor pozicionalasa es a szinek mind ezekkel tortennek.
 *  A terminalt nyers (raw) modba kell kapcsolni, hogy a billentyuleutesek
 *  azonnal, Enter nelkul es visszhang nelkul erkezzenek.
 * ===========================================================================
 */

/* a terminal elokeszitese: nyers mod, kurzor elrejtese, kepernyo torlese.
 * elmenti az eredeti beallitasokat, hogy kilepeskor visszaallithassuk. */
void render_init(void);

/* visszaallitja az eredeti terminalbeallitasokat (kurzor, raw mod). */
void render_restore(void);

/* kirajzolja a teljes jatekteret: keret, teglak, ut, labda, allapotsor. */
void render_draw(const game_t *g);

/* rovid sugo kirajzolasa a jatek ala (iranyitas) */
void render_help(void);

#endif /* ARKANOID_RENDER_H */
