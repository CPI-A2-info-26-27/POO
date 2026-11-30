#include <iostream>
#include <string>
#include <vector>

using namespace std;  // evite d'ecrire std:: devant cout, string, vector...

// NAMESPACE outils : regroupe les fonctions de calcul
namespace outils 
{
    // calcule x a la puissance n (ex : puissance(2, 3) = 8)
    float puissance(float x, int n) 
    {
        float res = 1;               // x^0 = 1
        for (int i = 0; i < n; i++)  // on multiplie n fois par x
            res = res * x;
        return res;
    }
}

// NAMESPACE polynome : regroupe les classes Expression, Monome, Polynome
namespace polynome
{
    //Classe abstraite Expression (PB 2) 
    // Classe mere commune au monome et au polynome.
    // Elle est abstraite : on ne peut pas creer d'objet Expression directement.
    class Expression 
    {
    public:
        // "= 0" -> methode virtuelle pure 
        virtual float calculer(float x) const = 0; 
        virtual string toString() const = 0;         // l'expression sous forme de texte
        virtual ~Expression() {}                     // destructeur virtuel (obligatoire avec l'heritage)
    };

    // Classe Monome : a * x^n
    // Toutes les methodes sont ecrites DANS la classe -> definition in-class (PB 4)
    class Monome : public Expression 
    {
    protected:          // protected : accessible par les classes filles (PB 3 : Monome peut etre derive)
        float coeff;    // le "a" dans a * x^n
        int degre;      // le "n" dans a * x^n

    public:
        // constructeur par defaut : monome nul (0)
        Monome() 
        {
            coeff = 0;
            degre = 0;
        }
        // constructeur avec parametres : ex Monome(3, 2) = 3x^2
        Monome(float c, int d) 
        {
            coeff = c;
            degre = d;
        }

        // accesseurs (getters) : const car ils ne modifient pas l'objet
        float getCoeff() const { return coeff; }
        int getDegre() const { return degre; }

        // calcule a * x^n en utilisant la fonction du namespace outils
        // override : on redefinit la methode de Expression
        float calculer(float x) const override 
        {
            return coeff * outils::puissance(x, degre);
        }


        // Derivee (PB 3)
        // Le resultat est mis dans "resultat", passe PAR REFERENCE (&) :
        //  - pas de retour par valeur -> pas de slicing
        //  - pas de new -> pas de fuite memoire
        //  - const -> le monome de depart n'est pas modifie (objet immuable)
        void deriver(Monome &resultat) const 
        {
            if (degre == 0) 
            {           // derivee d'une constante = 0
                resultat.coeff = 0;
                resultat.degre = 0;
            } 
            else 
            {
                resultat.coeff = coeff * degre;   // a * n
                resultat.degre = degre - 1;       // n - 1
            }
        }

        // transforme le monome en texte
        string toString() const override 
        {
            string s = to_string((int)coeff);   // le coefficient (converti en entier pour l'affichage)
            if (degre == 1)
                s += "x";                        // x^1 s'ecrit juste x
            else if (degre > 1)
                s += "x^" + to_string(degre);    // x^n
            return s;                            // degre 0 : juste le nombre
        }
    };

    // Classe Polynome : somme de monomes (PB 1)
    // Polynome HERITE aussi de Expression, mais PAS de Monome (PB 2).
    // Les methodes sont seulement DECLAREES ici,
    // leur code est ecrit apres la classe -> definition out-of-line (PB 4)
    class Polynome : public Expression 
    {
    private:
        // tableau de POINTEURS vers des monomes crees ailleurs
        // le polynome ne cree pas et ne detruit pas les monomes = AGREGATION (PB 1)
        vector<Monome*> termes;

    public:
        void ajouterTerme(Monome *m);       // ajoute un monome au polynome
        void enleverTerme(int i);           // retire le monome numero i
        int nbTermes() const;               // nombre de monomes
        float calculer(float x) const override;
        void deriver(Polynome &resultat, vector<Monome> &stockage) const;
        string toString() const override;
    };

    // "Polynome::" indique que la methode appartient a la classe Polynome
    void Polynome::ajouterTerme(Monome *m) 
    {
        termes.push_back(m);    // ajoute le pointeur a la fin du vector
    }

    void Polynome::enleverTerme(int i) 
    {
        termes.erase(termes.begin() + i);   // retire le pointeur, le monome lui n'est PAS detruit
    }

    int Polynome::nbTermes() const 
    {
        return termes.size();
    }

    // valeur du polynome = somme des valeurs de chaque monome
    float Polynome::calculer(float x) const 
    {
        float total = 0;
        for (int i = 0; i < nbTermes(); i++)
            total += termes[i]->calculer(x);   // -> car termes[i] est un pointeur
        return total;
    }

    // derivee du polynome = derivee de chaque monome
    // "stockage" contient les monomes derives (crees par l'appelant, dans le main)
    // "resultat" est le polynome derive qui pointe vers ces monomes
    void Polynome::deriver(Polynome &resultat, vector<Monome> &stockage) const 
    {
        stockage.resize(nbTermes());              // autant de monomes derives que de termes
        for (int i = 0; i < nbTermes(); i++) 
        {
            termes[i]->deriver(stockage[i]);      // on derive le monome i dans stockage[i]
            resultat.ajouterTerme(&stockage[i]);  // on l'ajoute au polynome resultat
        }
    }

    // transforme le polynome en texte : ex 3x^2 + 4x + 5
    string Polynome::toString() const 
    {
        string s = "";
        for (int i = 0; i < nbTermes(); i++) 
        {
            if (i > 0)
                s += " + ";                 // pas de "+" avant le premier terme
            s += termes[i]->toString();
        }
        return s;
    }

}

// NAMESPACE affichage
// Il contient une fonction toString, comme dans les classes de polynome.
// Grace aux namespaces, il n'y a PAS de conflit de noms (PB 4)
namespace affichage 
{
    // affiche n'importe quelle Expression (Monome ou Polynome) -> polymorphisme
    void toString(const polynome::Expression &e) 
    {
        cout << e.toString() << endl;
    }
}

int main() 
{
    // PB 1 : les monomes sont crees AVANT et EN DEHORS du polynome (agregation)
    polynome::Monome m1(3, 2);   // 3x^2
    polynome::Monome m2(4, 1);   // 4x
    polynome::Monome m3(5, 0);   // 5

    // on construit P(x) = 3x^2 + 4x + 5
    polynome::Polynome p;
    p.ajouterTerme(&m1);         // & : on donne l'adresse du monome
    p.ajouterTerme(&m2);
    p.ajouterTerme(&m3);

    cout << "P(x) = ";
    affichage::toString(p);                        // affiche 3x^2 + 4x + 5
    cout << "P(2) = " << p.calculer(2) << endl;    // 3*4 + 4*2 + 5 = 25

    // PB 3 : on prepare les objets qui vont recevoir le resultat
    polynome::Polynome dp;                         // le polynome derive
    vector<polynome::Monome> monomesDerives;       // les monomes derives
    p.deriver(dp, monomesDerives);                 // P'(x) = 6x + 4 + 0

    cout << "P'(x) = ";
    affichage::toString(dp);
    cout << "P'(2) = " << dp.calculer(2) << endl;  // 6*2 + 4 = 16

    // PB 3 : preuve que m1 n'a pas ete modifie par la derivation (immuable)
    cout << "m1 apres derivation : " << m1.toString() << endl;

    // PB 1 : on enleve un terme du polynome, mais le monome existe toujours (agregation)
    p.enleverTerme(2);
    cout << "P sans la constante : " << p.toString() << endl;
    cout << "m3 existe toujours : " << m3.toString() << endl;

    return 0;
}
