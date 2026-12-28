"use strict";
const $ = (id) => document.getElementById(id);
const states = {
  LOCKED: [
    "Verrouillé",
    "L’accès est fermé. Une demande de démarrage lance la vérification en deux étapes.",
    "Contact",
    "Poste de conduite",
    "Demander le démarrage",
  ],
  PIN: [
    "Vérification",
    "Première étape. Saisis ton code personnel à six chiffres.",
    "01 / 02",
    "Code personnel",
    "Vérifier le PIN",
  ],
  SENDING: [
    "Envoi en cours",
    "Le modem transmet le code au téléphone enregistré.",
    "02 / 02",
    "Envoi du SMS",
    "Patiente…",
  ],
  OTP: [
    "Code attendu",
    "Deuxième étape. Le code est valable pour cette demande uniquement.",
    "02 / 02",
    "Code reçu par SMS",
    "Valider le code",
  ],
  GRANTED: [
    "Accès autorisé",
    "Les deux facteurs sont validés. La LED verte représente l’autorisation de démarrage.",
    "Accès",
    "Autorisation active",
    "Reverrouiller",
  ],
  COOLDOWN: [
    "Accès suspendu",
    "Trois échecs consécutifs. Le prochain essai sera possible à la fin du délai.",
    "Protection",
    "Pause obligatoire",
    "Accès suspendu",
  ],
  OFF: [
    "Hors ligne",
    "Aucun état récent de la carte. Vérifie la connexion USB.",
    "Liaison",
    "En attente",
    "Indisponible",
  ],
};
const events = {
  START: "Demande de démarrage",
  BAD_PIN: "PIN incorrect · accès refusé",
  BAD_OTP: "Code SMS refusé · accès fermé",
  SMS_OK: "SMS accepté par le modem",
  SMS_FAIL: "Échec de transmission SMS",
  OTP_READY: "PIN accepté · code SMS attendu",
  SUCCESS: "Deux facteurs validés · accès autorisé",
  EXPIRED: "Délai dépassé · demande annulée",
  LOCK: "Retour au verrouillage",
  FAULT: "Mémoire indisponible",
  UNAVAILABLE: "Vérification indisponible · accès fermé",
};
let state = "",
  input = "",
  otp = "",
  deadline = 0,
  errors = 0,
  log = [],
  hardware = false,
  port,
  reader,
  last = 0,
  modem = "",
  busy = false;
function record(label, err = false) {
  const now = new Date();
  if (err) {
    notice(label);
    $("notice").scrollIntoView({ block: "nearest" });
  }
  if (label === events.START || label === events.SUCCESS)
    $("notice").hidden = true;
  log.unshift([now.toISOString(), label, hardware ? "USB" : "DEMO"]);
  log = log.slice(0, 100);
  const row = document.createElement("div");
  row.className = "cell" + (err ? " err" : "");
  for (const [tag, text] of [
    ["time", now.toLocaleTimeString("fr-FR")],
    ["b", err ? "ALERTE" : hardware ? "CARTE" : "DÉMO"],
    ["span", label],
  ]) {
    const part = document.createElement(tag);
    part.textContent = text;
    row.append(part);
  }
  $("history").prepend(row);
  if ($("history").children.length > 12) $("history").lastChild.remove();
}
function clearLog() {
  log = [];
  $("history").replaceChildren();
}
function displayInput() {
  $("digits").replaceChildren();
  for (let i = 0; i < 6; i++) {
    const v = document.createElement("span");
    v.textContent = i < input.length ? "●" : "·";
    $("digits").append(v);
  }
  $("action").disabled =
    busy ||
    ["OFF", "SENDING", "COOLDOWN"].includes(state) ||
    (typing() && input.length !== 6) ||
    (state === "LOCKED" && hardware && modem !== "READY");
}
function typing() {
  return state === "PIN" || state === "OTP";
}
function position(url) {
  const link = $("location");
  link.removeAttribute("href");
  if (!hardware) {
    link.textContent = "Fictive";
    return;
  }
  link.textContent = "Indisponible";
  if (/^https:\/\/maps\.google\.com\/\?q=-?\d+\.\d+,-?\d+\.\d+$/.test(url)) {
    link.href = url;
    link.textContent = "Voir la carte ↗";
  }
}
function render(next, seconds = 0) {
  deadline = seconds ? performance.now() + seconds * 1000 : 0;
  if (next === "OFF") $("link").textContent = "Aucune trame récente";
  if (next !== state) {
    input = "";
    busy = false;
    state = next;
  }
  const [title, desc, phase, prompt, action] = states[state];
  $("title").textContent = title;
  $("desc").textContent = desc;
  $("phase").textContent = phase;
  $("prompt").textContent = prompt;
  $("action").textContent = action + "   →";
  $("fails").textContent = state === "OFF" ? "—" : errors + " / 3";
  $("led").textContent =
    state === "OFF" ? "Inconnu" : state === "GRANTED" ? "Verte" : "Rouge";
  document.body.classList.toggle("ok", state === "GRANTED");
  $("hint").textContent = hardware
    ? modem === "CONFIG"
      ? "Configurer la carte avant utilisation."
      : modem === "BUSY" && state === "LOCKED"
        ? "Envoi SMS en cours. Patiente un instant."
        : modem === "WAIT"
          ? "En attente du modem."
          : state === "OTP"
            ? "Consulte ton téléphone."
            : "Maquette USB · commande locale."
    : state === "PIN"
      ? "PIN de démonstration : 246810"
      : state === "OTP"
        ? "Un seul essai pour ce code."
        : "Simulation locale · aucun SMS réel.";
  $("message").hidden = hardware || state !== "OTP";
  $("message").textContent = $("message").hidden ? "" : "SMS simulé · " + otp;
  for (const btn of $("keys").children) btn.disabled = !typing();
  displayInput();
  clock();
}
function key(k) {
  if (!typing() || busy) return;
  if (k === "⌫") input = input.slice(0, -1);
  else if (k === "C") input = "";
  else if (input.length < 6 && /^\d$/.test(k)) input += k;
  displayInput();
}
for (const k of "123456789C0⌫") {
  const btn = document.createElement("button");
  btn.textContent = k;
  btn.onclick = () => key(k);
  if (k === "⌫") btn.textContent = "←";
  if (k === "C" || k === "⌫")
    btn.setAttribute("aria-label", k === "C" ? "Effacer tout" : "Corriger");
  $("keys").append(btn);
}
function fail(code) {
  otp = "";
  errors++;
  record(events[code], true);
  record("SMS simulé · alerte et position fictive (36.71, 4.05)");
  if (errors >= 3) render("COOLDOWN", 60);
  else render("LOCKED");
}
function clock() {
  $("clock").textContent = new Date().toLocaleTimeString("fr-FR");
  const left = Math.max(0, Math.ceil((deadline - performance.now()) / 1000));
  $("timer").textContent = deadline ? left + " s" : "—";
}
function expire() {
  if (hardware) {
    if (state !== "OFF" && performance.now() - last > 2500) {
      modem = "";
      position("-");
      render("OFF");
      record("État de la carte inconnu", true);
    }
    return;
  }
  if (!deadline || performance.now() < deadline) return;
  if (typing()) fail("EXPIRED");
  else {
    errors = 0;
    record(events.LOCK);
    render("LOCKED");
  }
}
async function execute() {
  expire();
  if ($("action").disabled) return;
  if (hardware) {
    let writer;
    try {
      busy = true;
      const cmd = typing()
        ? state + " " + input
        : state === "GRANTED"
          ? "LOCK"
          : "START";
      input = "";
      displayInput();
      writer = port.writable.getWriter();
      await writer.write(new TextEncoder().encode(cmd + "\n"));
    } catch {
      record("Échec de la commande USB", true);
    } finally {
      if (writer) writer.releaseLock();
      busy = false;
      displayInput();
    }
    return;
  }
  switch (state) {
    case "LOCKED":
      record(events.START);
      render("PIN", 45);
      break;
    case "PIN":
      if (input !== "246810") {
        fail("BAD_PIN");
        break;
      }
      otp = String(
        crypto.getRandomValues(new Uint32Array(1))[0] % 1000000,
      ).padStart(6, "0");
      record("PIN accepté · SMS simulé généré");
      render("OTP", 90);
      break;
    case "OTP":
      if (input !== otp) {
        fail("BAD_OTP");
        break;
      }
      otp = "";
      errors = 0;
      record(events.SUCCESS);
      record("SMS simulé · autorisation de 15 s");
      render("GRANTED", 15);
      break;
    case "GRANTED":
      record(events.LOCK);
      render("LOCKED");
  }
}
$("action").onclick = execute;
document.addEventListener("keydown", (e) => {
  if (
    document.querySelector("dialog").open ||
    e.altKey ||
    e.ctrlKey ||
    e.metaKey
  )
    return;
  if (e.key === "Enter" && typing()) {
    e.preventDefault();
    execute();
  } else key(e.key === "Backspace" ? "⌫" : e.key);
});
function serialLine(line) {
  const [kind, code, seconds, count, status, url] = line.trim().split("|");
  if (kind === "E" && Object.hasOwn(events, code)) {
    record(events[code], /BAD|FAIL|FAULT|EXPIRED|UNAVAILABLE/.test(code));
    return;
  }
  if (kind !== "S" || !Object.hasOwn(states, code) || !url) return;
  last = performance.now();
  modem = status;
  errors = Number(count);
  position(url);
  $("link").textContent =
    {
      READY: "Modem initialisé",
      BUSY: "Envoi SMS",
      WAIT: "Recherche du modem",
      CONFIG: "Configuration requise",
    }[status] || "USB";
  if (code !== state || $("hint").dataset.modem !== modem) {
    $("hint").dataset.modem = modem;
    render(code, Number(seconds));
  } else deadline = Number(seconds) ? last + Number(seconds) * 1000 : 0;
}
function demo() {
  hardware = false;
  otp = "";
  errors = 0;
  modem = "";
  $("notice").hidden = true;
  $("mode").textContent = "Mode démo";
  $("link").textContent = "Simulation locale";
  $("reset").hidden = false;
  $("usb").textContent = "Connecter l’ESP32";
  clearLog();
  record("Simulation prête · véhicule verrouillé");
  position("-");
  render("LOCKED");
}
function notice(msg) {
  $("notice").textContent = msg;
  $("notice").hidden = false;
}
$("usb").onclick = async () => {
  if (hardware) {
    if (reader) await reader.cancel();
    else demo();
    return;
  }
  if (!navigator.serial) {
    notice(
      "Connexion USB indisponible. Utilise Chrome ou Edge sur ordinateur avec localhost.",
    );
    return;
  }
  $("usb").disabled = true;
  try {
    port = await navigator.serial.requestPort();
    await port.open({ baudRate: 115200 });
    hardware = true;
    otp = "";
    input = "";
    $("mode").textContent = "Carte USB";
    $("link").textContent = "Synchronisation";
    $("reset").hidden = true;
    $("notice").hidden = true;
    $("usb").textContent = "Déconnecter";
    $("usb").disabled = false;
    clearLog();
    position("-");
    render("OFF");
    record("Port USB ouvert");
    reader = port.readable.getReader();
    const decoder = new TextDecoder();
    let buffer = "";
    for (;;) {
      const { value, done } = await reader.read();
      if (done) break;
      buffer += decoder.decode(value, { stream: true });
      const parts = buffer.split("\n");
      buffer = parts.pop().slice(-512);
      parts.forEach(serialLine);
    }
  } catch (e) {
    if (e.name !== "NotFoundError")
      notice("Port indisponible. Vérifie le câble et ferme le moniteur série.");
  } finally {
    if (reader) {
      reader.releaseLock();
      reader = null;
    }
    if (port) {
      try {
        await port.close();
      } catch {}
      port = null;
    }
    if (hardware) {
      position("-");
      render("OFF");
      $("link").textContent = "USB déconnecté";
      $("usb").textContent = "Retour à la démo";
    }
    $("usb").disabled = false;
  }
};
$("export").onclick = () => {
  const csv = [
    "date_utc;evenement;mode",
    ...log.map((row) => row.join(";")),
  ].join("\r\n");
  const a = document.createElement("a");
  a.href = URL.createObjectURL(
    new Blob(["\uFEFF", csv], { type: "text/csv;charset=utf-8" }),
  );
  a.download = "sillage.csv";
  a.click();
  setTimeout(() => URL.revokeObjectURL(a.href), 1500);
};
$("guide").onclick = () => document.querySelector("dialog").showModal();
$("close").onclick = () => document.querySelector("dialog").close();
$("reset").onclick = demo;
demo();
setInterval(() => {
  expire();
  clock();
}, 200);
