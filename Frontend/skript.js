let parkingMjesta = [];

const API_URL = "http://localhost:5052/api/parking";

async function ucitajParking() {
  try {
    let odgovor = await fetch(API_URL);

    if (!odgovor.ok) {
      throw new Error("Greska prilikom ucitavanja podataka.");
    }

    let podaci = await odgovor.json();

    parkingMjesta = podaci.map((mjesto) => ({
      id: mjesto.id,
      zauzeto: mjesto.isOccupied,
    }));

    prikaziParking();
  } catch (error) {
    console.error("Greska:", error);
    console.error("Nije moguce povezati se sa backendom.");
  }
}

async function promijeniStatus(id) {
  let mjesto = parkingMjesta.find((p) => p.id === id);

  if (!mjesto) {
    return;
  }

  let noviStatus = !mjesto.zauzeto;

  try {
    let odgovor = await fetch(`${API_URL}/${id}/status`, {
      method: "PUT",

      headers: {
        "Content-Type": "application/json",
      },

      body: JSON.stringify(noviStatus),
    });

    if (!odgovor.ok) {
      throw new Error("Greska prilikom promjene statusa.");
    }

    let azuriranoMjesto = await odgovor.json();

    mjesto.zauzeto = azuriranoMjesto.isOccupied;

    prikaziParking();
  } catch (error) {
    console.error("Greska:", error);
    alert("Nije moguce promijeniti status parking mjesta.");
  }
}
async function otvoriRampu() {
  const btn = document.getElementById("btnOtvoriRampu");
  btn.disabled = true;
  btn.textContent = "Otvaranje rampe...";

  try {
    await fetch(`${API_URL}/rampa/otvori`, { method: "POST" });
  } catch (err) {
    console.error("Greška pri otvaranju rampe:", err);
  } finally {
    setTimeout(() => {
      btn.disabled = false;
      btn.textContent = "🚧 Otvori ulaznu rampu";
    }, 1500);
  }
}

function prikaziParking() {
  let slobodna = 0;
  let zauzeta = 0;

  parkingMjesta.forEach((mjesto) => {
    let kartica = document.querySelector(`[data-id="${mjesto.id}"]`);

    if (!kartica) return;

    let status = kartica.querySelector("p");

    if (mjesto.zauzeto) {
      kartica.classList.remove("free");
      kartica.classList.add("occupied");

      status.textContent = "Zauzeto";
      zauzeta++;
    } else {
      kartica.classList.remove("occupied");
      kartica.classList.add("free");

      status.textContent = "Slobodno";
      slobodna++;
    }
  });

  document.getElementById("slobodna").textContent = slobodna;
  document.getElementById("zauzeta").textContent = zauzeta;
  document.getElementById("ukupno").textContent = parkingMjesta.length;

  let statusBox = document.querySelector(".overall-status");
  let statusNaslov = document.getElementById("statusNaslov");
  let statusOpis = document.getElementById("statusOpis");

  if (zauzeta === parkingMjesta.length) {
    statusBox.classList.add("full");

    statusNaslov.textContent = "PARKING ZAUZET";
    statusOpis.textContent = "Sva parking mjesta su zauzeta.";
  } else if (zauzeta === 0) {
    statusBox.classList.remove("full");

    statusNaslov.textContent = "PARKING SLOBODAN";
    statusOpis.textContent = "Sva parking mjesta su slobodna.";
  } else {
    statusBox.classList.remove("full");

    statusNaslov.textContent = "IMA SLOBODNIH MJESTA";
    statusOpis.textContent = "Trenutno ima slobodnih parking mjesta.";
  }
}

ucitajParking();

setInterval(() => {
  ucitajParking();
}, 500);
