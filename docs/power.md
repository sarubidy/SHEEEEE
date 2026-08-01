# Système de combat

## Coup
- punch / mélée, dégat 5, consommation d'énergie -1
- kick / mélée, dégat 10, position vers le bas (accroupi et touche les jambes), consommation d'énergie -1
- lancement d'objet / moyenne distance, dégat 10, consommation d'énergie -1
- jump / déplacement, pas de dégat, distance de saut:1m consommation d'energie -1
- double jump, déplacement, pas de dégat, distance de saut:2m consommation d'energie -2
- dash, déplacement rapide vers l'adversaire le plus proche, dégat 2, consommation d'energie -2
- si la tête est touchée, dégat*2
- combos possible
 - jump + kick, permet de toucher la tête avec un coup de pied
 - dash + punch, dégat = (dégat dash + dégat punch)*2, consommation = consommation dash + consommation punch

## Pouvoir
- petit pouvoir / courte-moyenne distance, dégat 25, consommation d'énergie -25
- pouvoir utlime / innévitable, dégat 50, consommation d'énergie -50

## Tactique
- blockage / bloque les attaque de mélée, réduit les dégats d'attaque à distance de 75%, réduit pouvoir ultime de 50%
- recharge d'energie passif / automatique , + 1 par seconde hors combat
- recharge d'energie accélérée (méditation) / sort sur sois (like in Naruto ultimate ninja storm), + 12.5 par seconde de recharge 
- soin / sort sur sois, avec des objet de soins trouvable,
 - bandage : + 50 pv
 - potion : pv à 100%
 - poulet, viande : + 25pv
 - soda, chips : + 10pv

### Eveil
- Condition : pv restant à 25% ou moins, mais les soins sont toujours possibles durants et après l'éveil
- Activation : maintenir méditation plus que la jauge
- Avantage : boost l'éficacité des precédents paramètres de +50%
- durée 30 secondes
- Limites: 1 seule utilisation toutes les 90 secondes

## Jauge de base
- Energie : 100
- PV : 200
- Puissance : *1
- Dégat = dégat * puissance 