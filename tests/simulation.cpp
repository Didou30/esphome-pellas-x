// Banc de simulation PC de la machine d'états (aucun matériel nécessaire).
// Génération : python3 extraire_lambda.py ../carte-bruleur/carte-bruleur.yaml machine_gen.inc
// Compilation : g++ -std=c++17 -I. simulation.cpp -o simulation && ./simulation
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <string>
#include <algorithm>
#include <functional>

static uint32_t g_now = 1000;
static uint32_t millis() { return g_now; }
static bool g_verbeux = false;
#define ESP_LOGI(tag, ...) do { if (g_verbeux) { printf("  [%7.1fs] I ", g_now / 1000.0); printf(__VA_ARGS__); printf("\n"); } } while (0)
#define ESP_LOGW(tag, ...) do { if (g_verbeux) { printf("  [%7.1fs] W ", g_now / 1000.0); printf(__VA_ARGS__); printf("\n"); } } while (0)
#define ESP_LOGE(tag, ...) do { if (g_verbeux) { printf("  [%7.1fs] E ", g_now / 1000.0); printf(__VA_ARGS__); printf("\n"); } } while (0)
using std::to_string;

template <typename T> struct Global { T v; explicit Global(T x) : v(x) {} T &value() { return v; } };
struct Sensor { float state = NAN; void publish_state(float x) { state = x; } };
struct BinarySensor { bool state = false; };
struct TextSensor { std::string state; void publish_state(const std::string &s) { state = s; } };
struct Number { float state; explicit Number(float x) : state(x) {} };
struct TemplateSwitch { bool state = false; };

Global<int> *etat_bruleur = new Global<int>(5);
Global<bool> *commande_interne = new Global<bool>(false);

namespace esphome { namespace switch_ {
struct Switch {
  bool state = false;
  void turn_on() {   // reproduit le garde on_turn_on du YAML
    state = true;
    if (!commande_interne->value() && etat_bruleur->value() != 7) state = false;
  }
  void turn_off() { state = false; }
};
}}
using Relay = esphome::switch_::Switch;

struct LightValues { bool on = false; float b = 1.0f; bool is_on() const { return on; } float get_brightness() const { return b; } };
struct Light;
struct LightCall {
  Light *l; bool st = false; float b = -1;
  void set_state(bool s) { st = s; }
  void set_brightness(float x) { b = x; }
  void set_transition_length(uint32_t) {}
  void perform();
};
struct Light { LightValues current_values; LightCall make_call() { return LightCall{this}; } };
void LightCall::perform() { l->current_values.on = st; if (b >= 0) l->current_values.b = b; }

// ---- entités ----
Global<int> *code_defaut = new Global<int>(0);
Global<bool> *machine_initialisee = new Global<bool>(false);
Global<int> *sous_etape = new Global<int>(0);
Global<uint32_t> *t_entree_etat = new Global<uint32_t>(0), *t_sous_etape = new Global<uint32_t>(0),
    *t_absence_flamme = new Global<uint32_t>(0), *t_k0_manquant = new Global<uint32_t>(0), *t_k0_colle = new Global<uint32_t>(0);
Global<bool> *k0_voulu = new Global<bool>(false), *extinction_vidage = new Global<bool>(false), *demande_rearmement = new Global<bool>(false);
Global<int> *tentatives = new Global<int>(0);

Sensor *t1_temp = new Sensor, *t2_temp = new Sensor, *puissance_demandee = new Sensor;
BinarySensor *stb_ok = new BinarySensor, *k0_retour = new BinarySensor, *flamme_detectee = new BinarySensor, *rt_demande = new BinarySensor;
Relay *k0 = new Relay, *k1 = new Relay, *k2 = new Relay, *k3 = new Relay;
TemplateSwitch *sw_autorise = new TemplateSwitch, *sw_rt_requis = new TemplateSwitch, *sw_manuel = new TemplateSwitch;
TextSensor *txt_etat = new TextSensor, *txt_detail = new TextSensor, *txt_defaut = new TextSensor;
Light *ventilateur = new Light;
Number *n_consigne = new Number(60), *n_hysteresis = new Number(5), *n_bande = new Number(5),
    *n_p_min = new Number(30), *n_p_max = new Number(100), *n_p_stab = new Number(40), *n_p_surv = new Number(10),
    *n_cycle_vis = new Number(20), *n_vis_100 = new Number(8), *n_vent_min = new Number(35), *n_vent_100 = new Number(80),
    *n_vent_allumage = new Number(30), *n_vent_soufflage = new Number(100), *n_t_presoufflage = new Number(30),
    *n_t_dose = new Number(12), *n_t_chauffe = new Number(60), *n_t_allumage = new Number(480), *n_t_stab = new Number(180),
    *n_t_surv = new Number(900), *n_t_vidage = new Number(20), *n_t_soufflage = new Number(180), *n_t_ext_max = new Number(1200),
    *n_t_arret_min = new Number(120);

#include "machine_gen.inc"

// ---- modèle matériel + contrôles d'invariants ----
static bool k0_casse = false, k0_soude = false;
static int erreurs = 0;
static double t_vis1_s = 0;   // temps cumulé vis 1
static void materiel() { k0_retour->state = k0_soude || (k0->state && stb_ok->state && !k0_casse); }
static void invariants() {
  const bool alim = k0->state && k0_retour->state && stb_ok->state;
  int e = etat_bruleur->value();
  if (e != 7 && (k1->state || k2->state || k3->state) && !alim) { printf("  !! combustible/allumeur sans K0 confirmé (état %d)\n", e); erreurs++; }
  if (e == 6 && (k0->state || k1->state || k2->state || k3->state)) { printf("  !! sortie active en Défaut\n"); erreurs++; }
  if (e == 0 && (k0->state || k1->state || k2->state || k3->state)) { printf("  !! sortie active à l'Arrêt\n"); erreurs++; }
  if (k1->state) t_vis1_s += 0.2;
}
static void tick() { g_now += 200; materiel(); machine_tick(); materiel(); invariants(); }
static void avancer(double s) { for (int i = 0; i < (int) (s * 5); i++) tick(); }
static bool attendre(std::function<bool()> c, double max_s) { for (int i = 0; i < (int) (max_s * 5); i++) { if (c()) return true; tick(); } return c(); }
static int etat() { return etat_bruleur->value(); }
static void verifier(bool ok, const char *quoi) { printf("  %s %s\n", ok ? "OK " : "ÉCHEC", quoi); if (!ok) erreurs++; }

static void reinit() {
  g_now += 100000;
  etat_bruleur->value() = 5; machine_initialisee->value() = false; code_defaut->value() = 0; tentatives->value() = 0;
  k0_voulu->value() = false; t_absence_flamme->value() = 0; t_k0_manquant->value() = 0; t_k0_colle->value() = 0;
  for (Relay *r : {k0, k1, k2, k3}) r->state = false;
  stb_ok->state = true; rt_demande->state = true; sw_autorise->state = true; sw_rt_requis->state = true; sw_manuel->state = false;
  flamme_detectee->state = false; t1_temp->state = 40; t2_temp->state = 25; k0_casse = k0_soude = false; t_vis1_s = 0;
}
static void jusqu_au_fonctionnement() {
  reinit();
  attendre([] { return etat() == 1; }, 400);
  attendre([] { return etat() == 1 && sous_etape->value() == 4; }, 200);
  avancer(20); flamme_detectee->state = true;
  attendre([] { return etat() == 3; }, 400);
}

int main(int argc, char **) {
  g_verbeux = argc > 1;
  printf("1. Démarrage : soufflage de sécurité puis Arrêt, aucun combustible\n");
  reinit(); tick();
  verifier(etat() == 5 && !k1->state && !k2->state, "démarrage en Extinction sans vidage");
  verifier(attendre([] { return etat() == 0 || etat() == 1; }, 200), "retour à l'Arrêt après soufflage");

  printf("2. Cycle complet : allumage, stabilisation, fonctionnement, surveillance, extinction\n");
  reinit();
  verifier(attendre([] { return etat() == 1; }, 400), "allumage lancé (après anti-court-cycle)");
  verifier(attendre([] { return sous_etape->value() == 2; }, 60), "K0 armé puis pré-soufflage terminé");
  avancer(1); verifier(k1->state && k0->state, "dose initiale : vis 1 en marche, K0 armé");
  verifier(attendre([] { return sous_etape->value() == 3; }, 30), "chauffe allumeur");
  avancer(1); verifier(k3->state && !ventilateur->current_values.on, "allumeur ON, ventilateur arrêté pendant la chauffe");
  verifier(attendre([] { return sous_etape->value() == 4; }, 70), "ventilateur d'allumage");
  avancer(30); flamme_detectee->state = true; avancer(1);
  verifier(etat() == 2 && !k3->state, "flamme vue -> Stabilisation, allumeur coupé");
  verifier(attendre([] { return etat() == 3; }, 200), "Stabilisation -> Fonctionnement");
  t_vis1_s = 0; avancer(200);
  verifier(t_vis1_s > 70 && t_vis1_s < 90, "puissance max à T1=40 : vis 1 ≈ 8 s / 20 s");
  t1_temp->state = 58; t_vis1_s = 0; avancer(200);
  verifier(t_vis1_s > 40 && t_vis1_s < 56, "modulation à T1=58 : puissance réduite");
  t1_temp->state = 60.5; avancer(1);
  verifier(etat() == 4, "consigne atteinte -> Surveillance");
  t1_temp->state = 54; avancer(1);
  verifier(etat() == 3, "T1 <= consigne - hystérésis -> Fonctionnement");
  rt_demande->state = false; avancer(1);
  verifier(etat() == 5 && !k1->state, "fin de demande -> Extinction, vis 1 arrêtée");
  avancer(3); verifier(k2->state, "vis 2 vide le conduit");
  avancer(25); verifier(!k2->state && !k0->state && ventilateur->current_values.on, "vidage fini, K0 coupé, soufflage");
  flamme_detectee->state = false;
  verifier(attendre([] { return etat() == 0; }, 200), "Extinction -> Arrêt");

  printf("3. Échec d'allumage : 2 tentatives, la 2e sans nouvelle dose, puis Défaut\n");
  reinit(); attendre([] { return etat() == 1; }, 400); t_vis1_s = 0;
  verifier(attendre([] { return etat() == 6; }, 2000), "Défaut après les tentatives");
  verifier(code_defaut->value() == 8, "code 8 : échec d'allumage");
  verifier(t_vis1_s < 13, "une seule dose de granulés (≈ 12 s de vis 1)");

  printf("4. STB ouvert en fonctionnement\n");
  jusqu_au_fonctionnement(); avancer(3);
  stb_ok->state = false; tick();
  verifier(etat() == 6 && code_defaut->value() == 1 && !k1->state && !k2->state && !k3->state && !k0->state, "Défaut 1, tout coupé au même passage");
  verifier(ventilateur->current_values.on, "ventilateur maintenu (post-ventilation)");
  demande_rearmement->value() = true; tick();
  verifier(etat() == 6, "réarmement refusé tant que le STB est ouvert");
  stb_ok->state = true; demande_rearmement->value() = true; tick();
  verifier(etat() == 5 && code_defaut->value() == 0, "réarmement accepté -> soufflage");

  printf("5. Perte de flamme en fonctionnement\n");
  jusqu_au_fonctionnement(); flamme_detectee->state = false; avancer(29);
  verifier(etat() == 3, "toléré 29 s");
  avancer(2); verifier(etat() == 6 && code_defaut->value() == 9, "Défaut 9 après 30 s");

  printf("6. Surchauffe vis T2\n");
  jusqu_au_fonctionnement(); t2_temp->state = 75.5; tick();
  verifier(etat() == 6 && code_defaut->value() == 4 && !k1->state, "Défaut 4 immédiat");
  printf("7. Sonde T1 perdue en marche\n");
  jusqu_au_fonctionnement(); t1_temp->state = NAN; tick();
  verifier(etat() == 6 && code_defaut->value() == 7, "Défaut 7");
  printf("8. T1 >= 68 °C\n");
  jusqu_au_fonctionnement(); t1_temp->state = 68.2; tick();
  verifier(etat() == 6 && code_defaut->value() == 6, "Défaut 6");

  printf("9. K0 ne répond pas / K0 collé\n");
  reinit(); k0_casse = true; attendre([] { return etat() == 1; }, 400);
  verifier(attendre([] { return etat() == 6; }, 5), "pas de retour K0 -> Défaut");
  verifier(code_defaut->value() == 2 && t_vis1_s == 0, "code 2, aucune vis lancée");
  reinit(); avancer(10); k0_soude = true; avancer(3);
  verifier(etat() == 6 && code_defaut->value() == 3, "retour K0 sans commande -> Défaut 3");

  printf("10. Consigne plafonnée à 65 °C\n");
  jusqu_au_fonctionnement(); n_consigne->state = 85; t1_temp->state = 65.2; avancer(1);
  verifier(etat() == 4, "Surveillance à 65 °C même si consigne = 85");
  n_consigne->state = 60;

  printf("11. Commande manuelle depuis HA\n");
  reinit(); avancer(5); k1->turn_on();
  verifier(!k1->state, "K1 refusé hors mode Manuel");
  attendre([] { return etat() == 0; }, 300); sw_autorise->state = false; sw_manuel->state = true; tick(); tick();
  k0->turn_on(); materiel(); k1->turn_on(); tick();
  verifier(etat() == 7 && k1->state && k0->state, "mode Manuel : K0 et K1 commandables");
  stb_ok->state = false; tick();
  verifier(etat() == 6 && !k1->state && !k0->state, "STB ouvert en Manuel -> Défaut, tout coupé");

  printf("12. Verrouillage mémorisé à la remise sous tension\n");
  reinit(); code_defaut->value() = 9; tick();
  verifier(etat() == 6, "redémarre en Défaut si un défaut était mémorisé");

  printf("\n%s (%d erreur(s))\n", erreurs ? "ÉCHEC" : "TOUT EST OK", erreurs);
  return erreurs ? 1 : 0;
}
