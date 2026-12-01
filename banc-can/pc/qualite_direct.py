"""Suivi en direct du contrôle de qualité du bus, dans un navigateur.

    python qualite_direct.py            # lit les ports série des Nucleo
    python qualite_direct.py --demo     # sans matériel : nœuds simulés

Les quatre Nucleo portent le firmware `n1-qualite` à `n4-qualite`. Chacune écrit son état
quatre fois par seconde sur le port série de son ST-LINK (115200 bauds) :

    QC noeud=2 role=RX envoyees=1234 recues=1234 total=6000 etat=en_cours bus=error-active tec=0 rec=0

Ce script lit tous les ports série des ST-LINK branchés (par le hub), et sert une page sur
http://127.0.0.1:8770 qui montre, pour chaque nœud, les trames envoyées et reçues. Le
bouton « Relancer l'essai » envoie `r` à chaque nœud : N4 recommence, N1 à N3 repartent
de zéro. Les écrans OLED ne sont pas nécessaires.

Dépendance : pyserial (`python -m pip install pyserial`), sauf en mode --demo.
"""

from __future__ import annotations

import argparse
import json
import re
import threading
import time
import webbrowser
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

VID_ST = 0x0483                      # STMicroelectronics : port COM virtuel du ST-LINK
LIGNE = re.compile(r"^QC ((?:\w+=\S+\s*)+)$")
PERIME_S = 2.0                       # un nœud muet plus longtemps est donné « hors ligne »

etats: dict[int, dict] = {}          # numéro de nœud -> dernier état reçu
verrou = threading.Lock()
ports_ouverts: dict[str, object] = {}


def analyse(ligne: str) -> dict | None:
    """Champs d'une ligne « QC cle=valeur ... », ou None si ce n'en est pas une."""
    m = LIGNE.match(ligne.strip())
    if not m:
        return None
    champs = dict(c.split("=", 1) for c in m.group(1).split())
    try:
        return {
            "noeud": int(champs["noeud"]),
            "role": champs["role"],
            "envoyees": int(champs["envoyees"]),
            "recues": int(champs["recues"]),
            "total": int(champs["total"]),
            "etat": champs["etat"],
            "bus": champs["bus"],
            "tec": int(champs["tec"]),
            "rec": int(champs["rec"]),
        }
    except (KeyError, ValueError):
        return None


def enregistre(e: dict, port: str) -> None:
    e["port"] = port
    e["vu"] = time.monotonic()
    with verrou:
        etats[e["noeud"]] = e


def lit_port(nom: str) -> None:
    """Lit un port série jusqu'à ce qu'il disparaisse."""
    import serial

    try:
        with serial.Serial(nom, 115200, timeout=1) as s:
            ports_ouverts[nom] = s
            while True:
                brut = s.readline()
                if brut:
                    e = analyse(brut.decode("ascii", errors="replace"))
                    if e:
                        enregistre(e, nom)
    except Exception as err:  # port débranché, occupé par un autre logiciel...
        print(f"{nom} : {err}")
    finally:
        ports_ouverts.pop(nom, None)


def surveille_ports(choisis: list[str]) -> None:
    """Ouvre les ports des ST-LINK à mesure qu'ils apparaissent."""
    from serial.tools import list_ports

    while True:
        trouves = choisis or [p.device for p in list_ports.comports() if p.vid == VID_ST]
        for nom in trouves:
            if nom not in ports_ouverts:
                ports_ouverts[nom] = None
                threading.Thread(target=lit_port, args=(nom,), daemon=True).start()
                print(f"lecture de {nom}")
        time.sleep(2)


def relance() -> int:
    """Envoie « r » à chaque nœud ; renvoie le nombre de ports atteints."""
    n = 0
    for s in list(ports_ouverts.values()):
        try:
            if s is not None:
                s.write(b"r")
                n += 1
        except Exception:
            pass
    return n


# ---------------------------------------------------------------------------
#  Mode démonstration : quatre nœuds simulés, N2 perd quelques trames
# ---------------------------------------------------------------------------
demo_depart = [0.0]


def demo() -> None:
    total, duree = 6000, 60.0
    demo_depart[0] = time.monotonic() + 3
    while True:
        t = time.monotonic() - demo_depart[0]
        env = 0 if t < 0 else min(total, int(t / duree * total) + 1)
        etat = "attente" if t < 0 else ("en_cours" if env < total else "termine")
        enregistre({"noeud": 4, "role": "TX", "envoyees": env, "recues": 0, "total": total,
                    "etat": etat, "bus": "error-active", "tec": 0, "rec": 0}, "demo")
        for n, perte in ((1, 0), (2, 400), (3, 0)):
            rec = env - (env // perte if perte else 0)
            enregistre({"noeud": n, "role": "RX", "envoyees": env, "recues": rec, "total": total,
                        "etat": etat if env else "attente", "bus": "error-active", "tec": 0,
                        "rec": 0}, "demo")
        time.sleep(0.25)


# ---------------------------------------------------------------------------
#  Serveur
# ---------------------------------------------------------------------------
class Page(BaseHTTPRequestHandler):
    demo_actif = False

    def log_message(self, *args) -> None:  # pas de journal par requête
        pass

    def envoie(self, code: int, type_: str, corps: bytes) -> None:
        self.send_response(code)
        self.send_header("Content-Type", type_)
        self.send_header("Content-Length", str(len(corps)))
        self.send_header("Cache-Control", "no-store")
        self.end_headers()
        self.wfile.write(corps)

    def do_GET(self) -> None:
        if self.path == "/etat":
            now = time.monotonic()
            with verrou:
                noeuds = [dict(e, en_ligne=(now - e["vu"]) < PERIME_S, vu=None)
                          for _, e in sorted(etats.items())]
            self.envoie(200, "application/json",
                        json.dumps({"noeuds": noeuds, "demo": Page.demo_actif}).encode())
        elif self.path == "/":
            self.envoie(200, "text/html; charset=utf-8", HTML.encode("utf-8"))
        else:
            self.envoie(404, "text/plain", b"introuvable")

    def do_POST(self) -> None:
        if self.path == "/relance":
            if Page.demo_actif:
                demo_depart[0] = time.monotonic() + 3
                n = 4
            else:
                n = relance()
            self.envoie(200, "application/json", json.dumps({"ports": n}).encode())
        else:
            self.envoie(404, "text/plain", b"introuvable")


HTML = r"""<!doctype html>
<html lang="fr">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Contrôle de qualité du bus CAN</title>
<style>
  :root { --fond:#f3f4f6; --carte:#fff; --texte:#1c1f26; --gris:#6b7280; --trait:#e1e3e8;
          --accent:#f2b33d; --ok:#2e9d68; --alerte:#d9534f; }
  @media (prefers-color-scheme: dark) {
    :root { --fond:#15171c; --carte:#1f232b; --texte:#eef0f3; --gris:#9aa1ad; --trait:#2f3540; }
  }
  * { box-sizing: border-box; }
  body { margin:0; background:var(--fond); color:var(--texte);
         font:16px/1.4 system-ui, -apple-system, "Segoe UI", sans-serif; }
  main { max-width:1100px; margin:0 auto; padding:24px 16px 40px; }
  header { display:flex; flex-wrap:wrap; gap:12px; align-items:center; justify-content:space-between; }
  h1 { font-size:1.5rem; margin:0; }
  .sous { color:var(--gris); margin:4px 0 20px; }
  button { font:inherit; font-weight:600; padding:10px 18px; border:0; border-radius:8px;
           background:var(--accent); color:#1c1f26; cursor:pointer; }
  button:active { transform:translateY(1px); }
  .bandeau { background:var(--alerte); color:#fff; padding:8px 12px; border-radius:8px; margin-bottom:16px; }
  .emetteur, .noeud { background:var(--carte); border:1px solid var(--trait); border-radius:12px; padding:18px; }
  .emetteur { margin-bottom:16px; }
  .grille { display:grid; grid-template-columns:repeat(auto-fit, minmax(250px, 1fr)); gap:16px; }
  .tete { display:flex; justify-content:space-between; align-items:center; margin-bottom:10px; }
  .nom { font-size:1.2rem; font-weight:700; }
  .pastille { font-size:.8rem; font-weight:600; padding:3px 10px; border-radius:999px;
              background:var(--trait); color:var(--texte); }
  .pastille.ok { background:var(--ok); color:#fff; }
  .pastille.ko { background:var(--alerte); color:#fff; }
  .pastille.cours { background:var(--accent); color:#1c1f26; }
  .ligne { display:flex; justify-content:space-between; align-items:baseline; padding:6px 0;
           border-top:1px solid var(--trait); }
  .ligne span:first-child { color:var(--gris); }
  .nombre { font:700 1.9rem/1.1 ui-monospace, Menlo, Consolas, monospace; font-variant-numeric:tabular-nums; }
  .barre { height:10px; border-radius:5px; background:var(--trait); overflow:hidden; margin:10px 0 4px; }
  .barre i { display:block; height:100%; width:0; background:var(--accent); }
  .petit { color:var(--gris); font-size:.85rem; }
  .perte { font-weight:600; }
  .perte.ok { color:var(--ok); } .perte.ko { color:var(--alerte); }
  .vide { color:var(--gris); padding:30px 0; text-align:center; }
</style>
</head>
<body>
<main>
  <header>
    <div>
      <h1>Contrôle de qualité du bus CAN</h1>
      <div class="sous">N4 émet 6000 trames en une minute. N1, N2 et N3 les comptent.</div>
    </div>
    <button id="relance">Relancer l'essai</button>
  </header>
  <div id="bandeau" class="bandeau" hidden>Mode démonstration : nœuds simulés, aucune carte n'est lue.</div>
  <div id="emetteur"></div>
  <div id="noeuds" class="grille"></div>
  <div id="vide" class="vide">En attente des cartes… Vérifiez que le hub est branché et qu'aucun autre logiciel n'occupe les ports série.</div>
</main>
<script>
const fmt = (n) => n.toLocaleString("fr-FR");
const ETATS = { attente: ["En attente", ""], en_cours: ["Essai en cours", "cours"], termine: ["Terminé", "ok"] };

function pastille(n) {
  if (!n.en_ligne) return '<span class="pastille ko">Hors ligne</span>';
  if (n.bus !== "error-active") return `<span class="pastille ko">${n.bus}</span>`;
  const [texte, classe] = ETATS[n.etat] || [n.etat, ""];
  return `<span class="pastille ${classe}">${texte}</span>`;
}

function emetteur(n) {
  const pct = n.total ? Math.min(100, 100 * n.envoyees / n.total) : 0;
  return `<section class="emetteur">
    <div class="tete"><span class="nom">N${n.noeud} · émetteur</span>${pastille(n)}</div>
    <div class="ligne"><span>Trames envoyées</span><span class="nombre">${fmt(n.envoyees)} <span class="petit">/ ${fmt(n.total)}</span></span></div>
    <div class="barre"><i style="width:${pct}%"></i></div>
    <div class="petit">Bus : ${n.bus} · TEC ${n.tec} · REC ${n.rec} · ${n.port}</div>
  </section>`;
}

function recepteur(n) {
  const perdues = Math.max(0, n.envoyees - n.recues);
  const taux = n.envoyees ? (100 * n.recues / n.envoyees).toFixed(2).replace(".", ",") : "–";
  return `<section class="noeud">
    <div class="tete"><span class="nom">N${n.noeud}</span>${pastille(n)}</div>
    <div class="ligne"><span>Trames envoyées</span><span class="nombre">${fmt(n.envoyees)}</span></div>
    <div class="ligne"><span>Trames reçues</span><span class="nombre">${fmt(n.recues)}</span></div>
    <div class="ligne"><span>Perdues</span><span class="perte ${perdues ? "ko" : "ok"}">${fmt(perdues)} · ${taux} % reçues</span></div>
    <div class="petit">Bus : ${n.bus} · TEC ${n.tec} · REC ${n.rec} · ${n.port}</div>
  </section>`;
}

async function rafraichit() {
  try {
    const d = await (await fetch("/etat")).json();
    document.getElementById("bandeau").hidden = !d.demo;
    document.getElementById("vide").hidden = d.noeuds.length > 0;
    document.getElementById("emetteur").innerHTML = d.noeuds.filter(n => n.role === "TX").map(emetteur).join("");
    document.getElementById("noeuds").innerHTML = d.noeuds.filter(n => n.role === "RX").map(recepteur).join("");
  } catch (e) { /* serveur arrêté : on réessaie */ }
}
document.getElementById("relance").addEventListener("click", () => fetch("/relance", { method: "POST" }));
setInterval(rafraichit, 300);
rafraichit();
</script>
</body>
</html>
"""


def main() -> None:
    p = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    p.add_argument("--demo", action="store_true", help="nœuds simulés, sans matériel")
    p.add_argument("--port", action="append", default=[],
                   help="port série à lire (répétable) ; par défaut, tous ceux des ST-LINK")
    p.add_argument("--http", type=int, default=8770, help="port de la page (défaut : 8770)")
    p.add_argument("--sans-navigateur", action="store_true", help="ne pas ouvrir le navigateur")
    a = p.parse_args()

    Page.demo_actif = a.demo
    if a.demo:
        threading.Thread(target=demo, daemon=True).start()
    else:
        try:
            import serial  # noqa: F401
        except ImportError:
            raise SystemExit("pyserial manquant : python -m pip install pyserial")
        threading.Thread(target=surveille_ports, args=(a.port,), daemon=True).start()

    serveur = ThreadingHTTPServer(("127.0.0.1", a.http), Page)
    url = f"http://127.0.0.1:{a.http}"
    print(f"Suivi du contrôle de qualité : {url}  (Ctrl+C pour arrêter)")
    if not a.sans_navigateur:
        webbrowser.open(url)
    try:
        serveur.serve_forever()
    except KeyboardInterrupt:
        pass


if __name__ == "__main__":
    main()
