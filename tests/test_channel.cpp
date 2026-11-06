#include "Channel.hpp"
#include "Client.hpp"
#include <iostream>
#include <ctime>

// Nombre de tests ratés, affiché à la fin.
static int g_failures = 0;

// Affiche [OK] si la condition est vraie, [KO] sinon.
static void check(const std::string &label, bool ok) {
    if (ok)
        std::cout << "  [OK] " << label << "\n";
    else {
        std::cout << "  [KO] " << label << "\n";
        g_failures++;
    }
}

static void testCreation() {
    std::cout << "=== CRÉATION ===\n";
    Channel c("#Salon");

    check("le nom garde sa casse : #Salon", c.getName() == "#Salon");
    check("la date de création est maintenant",
          c.getCreationTime() <= time(NULL) && c.getCreationTime() > time(NULL) - 5);
    check("un canal neuf est vide", c.isEmpty());
    check("un canal neuf a 0 membre", c.getMemberCount() == 0);
}

static void testMembres() {
    std::cout << "=== MEMBRES ===\n";
    Channel c("#membres");
    Client alice(4, "127.0.0.1");
    Client anna(5, "127.0.0.1");
    Client sarah(6, "127.0.0.1");
    Client mona(7, "127.0.0.1");

    c.addMember(&alice);
    c.addMember(&anna);
    c.addMember(&sarah);
    check("après 3 ajouts, le canal n'est plus vide", !c.isEmpty());
    check("après 3 ajouts, 3 membres", c.getMemberCount() == 3);

    c.addMember(&alice);
    check("alice ajoutée 2 fois : toujours 3 membres", c.getMemberCount() == 3);
    check("alice est membre", c.isMember(&alice));
    check("mona n'est pas membre", !c.isMember(&mona));

    c.removeMember(&anna);
    check("anna retirée n'est plus membre", !c.isMember(&anna));
    check("anna retirée : 2 membres", c.getMemberCount() == 2);

    c.removeMember(&mona);
    check("retirer mona (absente) : toujours 2 membres", c.getMemberCount() == 2);

    c.removeMember(&alice);
    c.removeMember(&sarah);
    check("tout le monde retiré : le canal est vide", c.isEmpty());
}

static void testOperateurs() {
    std::cout << "=== OPÉRATEURS ===\n";
    Channel c("#ops");
    Client alice(4, "127.0.0.1");
    Client anna(5, "127.0.0.1");
    Client sarah(6, "127.0.0.1");
    Client mona(7, "127.0.0.1");

    c.addMember(&alice);
    c.addMember(&anna);
    check("un membre n'est pas opérateur d'office", !c.isOperator(&alice));

    c.addOperator(&alice);
    check("alice devient opératrice", c.isOperator(&alice));
    check("anna n'est pas opératrice", !c.isOperator(&anna));

    c.addOperator(&mona);
    check("mona (non membre) ne peut pas devenir opératrice", !c.isOperator(&mona));

    c.removeOperator(&alice);
    check("alice n'est plus opératrice", !c.isOperator(&alice));
    check("alice est toujours membre", c.isMember(&alice));

    c.addOperator(&anna);
    c.removeMember(&anna);
    check("anna partie n'est plus membre", !c.isMember(&anna));
    check("anna partie n'est plus opératrice", !c.isOperator(&anna));

    c.removeOperator(&sarah);
    check("retirer sarah (ni membre ni op) : toujours 1 membre", c.getMemberCount() == 1);
}

static void testSujet() {
    std::cout << "=== SUJET ===\n";
    Channel c("#sujet");

    check("un canal neuf n'a pas de sujet", !c.hasTopic());
    check("un canal neuf a un sujet vide", c.getTopic() == "");

    c.setTopic("Réunion à 14h");
    check("après setTopic, le canal a un sujet", c.hasTopic());
    check("le sujet est « Réunion à 14h »", c.getTopic() == "Réunion à 14h");

    c.setTopic("Nouveau sujet");
    check("le nouveau sujet remplace l'ancien", c.getTopic() == "Nouveau sujet");

    c.setTopic("");
    check("setTopic(\"\") efface le sujet", !c.hasTopic());
    check("le sujet effacé est vide", c.getTopic() == "");
}

static void testModes() {
    std::cout << "=== MODES ===\n";
    Channel c("#modes");

    check("neuf : pas +i", !c.isInviteOnly());
    check("neuf : pas +t", !c.isTopicLocked());
    check("neuf : pas +k", !c.hasKey());
    check("neuf : pas +l", !c.hasLimit());

    c.setInviteOnly(true);
    c.setTopicLocked(true);
    check("+i actif", c.isInviteOnly());
    check("+t actif", c.isTopicLocked());

    c.setInviteOnly(false);
    check("-i : i inactif", !c.isInviteOnly());
    check("-i : t n'a pas bougé", c.isTopicLocked());

    c.setKey("secret");
    check("+k secret : il y a une clé", c.hasKey());
    check("+k secret : la clé est « secret »", c.getKey() == "secret");

    c.removeKey();
    check("-k : plus de clé", !c.hasKey());
    check("-k : la clé est vide", c.getKey() == "");

    c.setLimit(5);
    check("+l 5 : il y a une limite", c.hasLimit());
    check("+l 5 : la limite vaut 5", c.getLimit() == 5);

    c.removeLimit();
    check("-l : plus de limite", !c.hasLimit());
    check("-l : la limite vaut 0", c.getLimit() == 0);

    c.setLimit(-3);
    check("une limite négative compte comme « pas de limite »", !c.hasLimit());
}

static void testInvites() {
    std::cout << "=== INVITES ===\n";
    Channel c("#Invites");

    check("neuf : bob n'a pas été invité", !c.isInvited("bob"));
    c.invite("bob");
    check("Bob a été invité dans le channel", c.isInvited("bob"));
    check("BOB marche tout comme bob", c.isInvited("BOB"));
    check("Bob marche tout comme bob", c.isInvited("Bob"));
    check("Alice n'est pas invité", !c.isInvited("Alice"));
    c.invite("bob"); // invite une deuxieme fois
    c.removeInvite("BOB");
    check("invité 2 fois bob, retiré une fois : il n'est plus invité", !c.isInvited("bob"));
    c.removeInvite("Bob");
    check("Bob a été supprimé, le supprimer une deuxième fois ne fait rien", !c.isInvited("bob"));
}

static void testModeString() {
    std::cout << "=== MODES STRING ===\n";
    Channel  c("#ModesString");

// faire le test !!!
}

int main(void) {
    testCreation();
    testMembres();
    testOperateurs();
    testSujet();
    testModes();
    testInvites();
    testModeString();

    std::cout << "\n";
    if (g_failures == 0)
        std::cout << "Tous les tests passent.\n";
    else
        std::cout << g_failures << " test(s) en échec.\n";
    return g_failures != 0;
}
