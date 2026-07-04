#ifndef INDEX_H
#define INDEX_H

#include <Arduino.h>

const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Study Coach Portal</title>
<link href="https://fonts.googleapis.com/css2?family=Outfit:wght@400;500;700&display=swap" rel="stylesheet">
<style>
:root {
  --bg-color: #0b0f19;
  --panel-bg: rgba(20, 26, 40, 0.7);
  --border-color: rgba(255, 255, 255, 0.08);
  --primary-color: #8b5cf6;
  --primary-hover: #a78bfa;
  --text-color: #e2e8f0;
  --text-muted: #94a3b8;
  --success-color: #10b981;
  --danger-color: #ef4444;
}
body {
  background-color: var(--bg-color);
  color: var(--text-color);
  font-family: 'Outfit', sans-serif;
  margin: 0;
  padding: 0;
}
.container {
  max-width: 800px;
  margin: 40px auto;
  padding: 20px;
}
.header {
  text-align: center;
  margin-bottom: 30px;
}
.header h1 {
  font-size: 2.5rem;
  background: linear-gradient(135deg, #a78bfa 0%, #8b5cf6 100%);
  -webkit-background-clip: text;
  -webkit-text-fill-color: transparent;
  margin-bottom: 5px;
  margin-top: 0;
}
.header p {
  color: var(--text-muted);
  margin: 0;
}
.card-panel {
  background: var(--panel-bg);
  backdrop-filter: blur(12px);
  border: 1px solid var(--border-color);
  border-radius: 16px;
  padding: 30px;
  box-shadow: 0 8px 32px 0 rgba(0, 0, 0, 0.3);
  margin-bottom: 20px;
}
.tabs {
  display: flex;
  gap: 10px;
  margin-bottom: 25px;
  border-bottom: 1px solid var(--border-color);
  padding-bottom: 15px;
}
.tab-btn {
  background: none;
  border: none;
  color: var(--text-muted);
  font-size: 1rem;
  cursor: pointer;
  padding: 10px 20px;
  border-radius: 8px;
  transition: all 0.3s ease;
  font-family: 'Outfit', sans-serif;
  font-weight: 500;
}
.tab-btn:hover {
  color: var(--text-color);
  background: rgba(255, 255, 255, 0.05);
}
.tab-btn.active {
  background: var(--primary-color);
  color: #fff;
}
.tab-content {
  display: none;
}
.tab-content.active {
  display: block;
}
.upload-zone {
  border: 2px dashed var(--border-color);
  border-radius: 12px;
  padding: 40px;
  text-align: center;
  cursor: pointer;
  transition: border-color 0.3s ease, background 0.3s ease;
  margin-bottom: 20px;
  background: rgba(255, 255, 255, 0.02);
}
.upload-zone:hover {
  border-color: var(--primary-color);
  background: rgba(139, 92, 246, 0.04);
}
.upload-zone svg {
  width: 48px;
  height: 48px;
  fill: var(--text-muted);
  margin-bottom: 10px;
}
.upload-zone p {
  color: var(--text-muted);
  margin: 10px 0 0;
  font-size: 0.95rem;
}
input[type="text"], select, input[type="number"] {
  background: rgba(255, 255, 255, 0.05);
  border: 1px solid var(--border-color);
  color: var(--text-color);
  padding: 10px 14px;
  border-radius: 8px;
  outline: none;
  transition: border-color 0.3s ease, box-shadow 0.3s ease;
  font-size: 0.95rem;
  font-family: 'Outfit', sans-serif;
}
input[type="text"]:focus, select:focus, input[type="number"]:focus {
  border-color: var(--primary-color);
  box-shadow: 0 0 0 2px rgba(139, 92, 246, 0.2);
}
.btn {
  background: var(--primary-color);
  color: #fff;
  border: none;
  padding: 12px 24px;
  border-radius: 8px;
  cursor: pointer;
  font-weight: 500;
  font-family: 'Outfit', sans-serif;
  transition: background 0.3s ease, transform 0.1s ease;
  display: inline-flex;
  align-items: center;
  justify-content: center;
  gap: 8px;
  font-size: 0.95rem;
}
.btn:hover {
  background: var(--primary-hover);
}
.btn:active {
  transform: scale(0.98);
}
.btn-secondary {
  background: rgba(255, 255, 255, 0.08);
  color: var(--text-color);
}
.btn-secondary:hover {
  background: rgba(255, 255, 255, 0.15);
}
.btn-danger {
  background: var(--danger-color);
}
.btn-danger:hover {
  background: #f87171;
}
.card-row {
  display: flex;
  gap: 12px;
  margin-bottom: 12px;
  align-items: center;
}
.card-row input {
  flex: 1;
}
.action-bar {
  display: flex;
  justify-content: space-between;
  margin-top: 20px;
  border-top: 1px solid var(--border-color);
  padding-top: 20px;
}
.form-group {
  display: flex;
  flex-direction: column;
  gap: 8px;
  margin-bottom: 15px;
}
.form-group label {
  color: var(--text-muted);
  font-size: 0.9rem;
}
.timezone-row {
  display: flex;
  gap: 10px;
  align-items: center;
}
.toast {
  position: fixed;
  bottom: 20px;
  right: 20px;
  background: #1e293b;
  border-left: 4px solid var(--primary-color);
  color: var(--text-color);
  padding: 16px 24px;
  border-radius: 8px;
  box-shadow: 0 10px 15px -3px rgba(0,0,0,0.5);
  transform: translateY(100px);
  opacity: 0;
  transition: all 0.4s cubic-bezier(0.16, 1, 0.3, 1);
  z-index: 1000;
  font-weight: 500;
}
.toast.show {
  transform: translateY(0);
  opacity: 1;
}
.toast.success {
  border-left-color: var(--success-color);
}
.toast.error {
  border-left-color: var(--danger-color);
}
</style>
</head>
<body>
<div class="container">
  <div class="header">
    <h1>Study Coach Portal</h1>
    <p>Upload PDFs, configure flashcards, manage tasks, and set preferences</p>
  </div>
  
  <div class="card-panel">
    <div class="tabs">
      <button class="tab-btn active" data-tab="flashcards-tab">Flashcards</button>
      <button class="tab-btn" data-tab="tasks-tab">Tasks Pool</button>
      <button class="tab-btn" data-tab="settings-tab">Settings</button>
    </div>
    
    <!-- Flashcards Tab -->
    <div id="flashcards-tab" class="tab-content active">
      <div class="upload-zone" id="upload-zone">
        <svg viewBox="0 0 24 24"><path d="M19 13h-6v6h-2v-6H5v-2h6V5h2v6h6v2z"/></svg>
        <h3>Parse Flashcards from PDF / TXT / CSV</h3>
        <p>Drag and drop a PDF or Anki text export here, or click to upload</p>
        <input type="file" id="pdf-file" accept="application/pdf, text/plain, text/csv, text/tab-separated-values" style="display:none">
      </div>
      
      <div id="cards-list"></div>
      
      <div class="action-bar">
        <button class="btn btn-secondary" id="add-card-btn">Add New Card</button>
        <button class="btn" id="save-cards-btn">Upload Flashcards</button>
      </div>
    </div>
    
    <!-- Tasks Tab -->
    <div id="tasks-tab" class="tab-content">
      <h3>Student Task Pool</h3>
      <p style="color: var(--text-muted); margin-bottom: 20px; font-size: 0.9rem;">
        These tasks will be available in the pool. Levels up are recognized dynamically by descriptive names.
      </p>
      <div id="tasks-list"></div>
      <div class="action-bar">
        <button class="btn btn-secondary" id="add-task-btn">Add Pool Task</button>
        <button class="btn" id="save-tasks-btn">Save Tasks</button>
      </div>
    </div>
    
    <!-- Settings Tab -->
    <div id="settings-tab" class="tab-content">
      <h3>NTP Time Settings</h3>
      <p style="color: var(--text-muted); margin-bottom: 20px; font-size: 0.9rem;">
        Configure the local timezone offset relative to UTC/GMT.
      </p>
      <div class="form-group">
        <label>Timezone Offset</label>
        <div class="timezone-row">
          <select id="timezone-sign" style="width: 80px;">
            <option value="plus">UTC+</option>
            <option value="minus">UTC-</option>
          </select>
          <input type="number" id="timezone-hours" placeholder="Hours" min="0" max="14" style="width: 80px;">
          <span>:</span>
          <input type="number" id="timezone-minutes" placeholder="Minutes" min="0" max="59" style="width: 80px;">
        </div>
      </div>
      <div class="action-bar" style="justify-content: flex-end;">
        <button class="btn" id="save-config-btn">Save Settings</button>
      </div>
    </div>
  </div>
</div>

<div class="toast" id="toast">Message</div>

<script>
/* ========== All JavaScript – NO external script tags ========== */
let flashcards = [];
let tasks = [];

const tabs = document.querySelectorAll('.tab-btn');
const contents = document.querySelectorAll('.tab-content');
const toast = document.getElementById('toast');
const fileInput = document.getElementById('pdf-file');
const uploadZone = document.getElementById('upload-zone');
const cardsList = document.getElementById('cards-list');
const tasksList = document.getElementById('tasks-list');

tabs.forEach(tab => {
  tab.addEventListener('click', () => {
    tabs.forEach(t => t.classList.remove('active'));
    contents.forEach(c => c.classList.remove('active'));
    tab.classList.add('active');
    document.getElementById(tab.dataset.tab).classList.add('active');
  });
});

function showToast(msg, type = 'info') {
  toast.textContent = msg;
  toast.className = 'toast show ' + type;
  setTimeout(() => { toast.classList.remove('show'); }, 3000);
}

async function loadData() {
  try {
    let res = await fetch('/api/flashcards');
    flashcards = await res.json();
    renderFlashcards();
  } catch(e) { showToast('Failed to load flashcards', 'error'); }

  try {
    let res = await fetch('/api/tasks');
    tasks = await res.json();
    renderTasks();
  } catch(e) { showToast('Failed to load tasks', 'error'); }

  try {
    let res = await fetch('/api/config');
    let config = await res.json();
    let totalOffset = config.gmtOffset || 20700;
    let sign = totalOffset >= 0 ? 1 : -1;
    let absOffset = Math.abs(totalOffset);
    let hrs = Math.floor(absOffset / 3600);
    let mins = Math.floor((absOffset % 3600) / 60);
    document.getElementById('timezone-sign').value = sign === 1 ? 'plus' : 'minus';
    document.getElementById('timezone-hours').value = hrs;
    document.getElementById('timezone-minutes').value = mins;
  } catch(e) { showToast('Failed to load settings', 'error'); }
}

function renderFlashcards() {
  cardsList.innerHTML = '';
  if (flashcards.length === 0) {
    cardsList.innerHTML = '<p style="color: var(--text-muted); text-align: center; padding: 20px;">No flashcards found. Create or upload some.</p>';
  }
  flashcards.forEach((card, index) => {
    const row = document.createElement('div');
    row.className = 'card-row';
    row.innerHTML = '<input type="text" value="'+escapeHtml(card.q)+'" placeholder="Question" maxlength="39" oninput="updateCard('+index+', \'q\', this.value)">' +
                    '<input type="text" value="'+escapeHtml(card.a)+'" placeholder="Answer" maxlength="39" oninput="updateCard('+index+', \'a\', this.value)">' +
                    '<button class="btn btn-secondary btn-danger" onclick="deleteCard('+index+')" style="padding: 10px;">Remove</button>';
    cardsList.appendChild(row);
  });
}

function escapeHtml(text) {
  if (!text) return '';
  return text.replace(/&/g, "&amp;").replace(/</g, "&lt;").replace(/>/g, "&gt;").replace(/"/g, "&quot;").replace(/'/g, "&#039;");
}

window.updateCard = (idx, field, val) => { flashcards[idx][field] = val; };
window.deleteCard = (idx) => { flashcards.splice(idx, 1); renderFlashcards(); };

document.getElementById('add-card-btn').addEventListener('click', () => {
  if (flashcards.length >= 30) { showToast('Max card limit reached', 'error'); return; }
  flashcards.push({ q: '', a: '' });
  renderFlashcards();
});

function renderTasks() {
  tasksList.innerHTML = '';
  if (tasks.length === 0) {
    tasksList.innerHTML = '<p style="color: var(--text-muted); text-align: center; padding: 20px;">Task pool is empty.</p>';
  }
  tasks.forEach((task, index) => {
    const row = document.createElement('div');
    row.className = 'card-row';
    row.innerHTML = '<input type="text" value="'+escapeHtml(task)+'" placeholder="Task description" maxlength="24" oninput="updateTask('+index+', this.value)">' +
                    '<button class="btn btn-secondary btn-danger" onclick="deleteTask('+index+')" style="padding: 10px;">Remove</button>';
    tasksList.appendChild(row);
  });
}

window.updateTask = (idx, val) => { tasks[idx] = val; };
window.deleteTask = (idx) => { tasks.splice(idx, 1); renderTasks(); };

document.getElementById('add-task-btn').addEventListener('click', () => {
  if (tasks.length >= 20) { showToast('Max task pool limit reached', 'error'); return; }
  tasks.push('');
  renderTasks();
});

document.getElementById('save-cards-btn').addEventListener('click', async () => {
  let cleanCards = flashcards.filter(c => c.q.trim() && c.a.trim());
  try {
    let res = await fetch('/api/flashcards', { method: 'POST', headers: {'Content-Type': 'application/json'}, body: JSON.stringify(cleanCards) });
    if (res.ok) showToast('Flashcards saved!', 'success');
    else showToast('Failed to save', 'error');
  } catch(e) { showToast('Network error', 'error'); }
});

document.getElementById('save-tasks-btn').addEventListener('click', async () => {
  let cleanTasks = tasks.filter(t => t.trim());
  try {
    let res = await fetch('/api/tasks', { method: 'POST', headers: {'Content-Type': 'application/json'}, body: JSON.stringify(cleanTasks) });
    if (res.ok) showToast('Tasks saved!', 'success');
    else showToast('Failed to save', 'error');
  } catch(e) { showToast('Network error', 'error'); }
});

document.getElementById('save-config-btn').addEventListener('click', async () => {
  let sign = document.getElementById('timezone-sign').value === 'plus' ? 1 : -1;
  let hrs = parseInt(document.getElementById('timezone-hours').value) || 0;
  let mins = parseInt(document.getElementById('timezone-minutes').value) || 0;
  let totalOffset = sign * ((hrs * 3600) + (mins * 60));
  try {
    let res = await fetch('/api/config', { method: 'POST', headers: {'Content-Type': 'application/json'}, body: JSON.stringify({gmtOffset: totalOffset, daylightOffset: 0}) });
    if (res.ok) showToast('Timezone saved!', 'success');
    else showToast('Failed to save', 'error');
  } catch(e) { showToast('Network error', 'error'); }
});

/* ---------- PDF/Text handling (dynamic load) ---------- */
uploadZone.addEventListener('click', () => fileInput.click());
fileInput.addEventListener('change', handleFileSelect);
uploadZone.addEventListener('dragover', e => { e.preventDefault(); uploadZone.style.borderColor = 'var(--primary-color)'; });
uploadZone.addEventListener('dragleave', () => { uploadZone.style.borderColor = 'var(--border-color)'; });
uploadZone.addEventListener('drop', e => {
  e.preventDefault();
  uploadZone.style.borderColor = 'var(--border-color)';
  if (e.dataTransfer.files.length) {
    fileInput.files = e.dataTransfer.files;
    handleFileSelect({ target: fileInput });
  }
});

let pdfjsLoaded = false;
function loadPdfJs() {
  return new Promise((resolve, reject) => {
    if (pdfjsLoaded) { resolve(window.pdfjsLib); return; }
    if (window.pdfjsLib) { pdfjsLoaded = true; resolve(window.pdfjsLib); return; }
    const script = document.createElement('script');
    script.src = 'https://cdnjs.cloudflare.com/ajax/libs/pdf.js/2.16.105/pdf.min.js';
    script.onload = () => {
      if (window['pdfjs-dist/build/pdf']) {
        window['pdfjs-dist/build/pdf'].GlobalWorkerOptions.workerSrc = 'https://cdnjs.cloudflare.com/ajax/libs/pdf.js/2.16.105/pdf.worker.min.js';
        pdfjsLoaded = true;
        resolve(window['pdfjs-dist/build/pdf']);
      } else { reject(new Error('pdf.js object missing')); }
    };
    script.onerror = () => reject(new Error('PDF.js load failed'));
    document.head.appendChild(script);
  });
}

async function handleFileSelect(e) {
  const file = e.target.files[0];
  if (!file) return;

  const isPdf = file.type === 'application/pdf' || file.name.toLowerCase().endsWith('.pdf');
  const isTxt = file.type === 'text/plain' || file.type === 'text/csv' || file.name.toLowerCase().endsWith('.txt') || file.name.toLowerCase().endsWith('.csv') || file.name.toLowerCase().endsWith('.tsv');

  if (!isPdf && !isTxt) {
    showToast('Please select a valid PDF or TXT/CSV/TSV file', 'error');
    return;
  }

  if (isPdf) {
    try {
      showToast('Loading PDF parser...', 'info');
      const pdfjsLib = await loadPdfJs();
      showToast('Reading PDF...', 'info');
      const reader = new FileReader();
      reader.onload = async function() {
        try {
          const typedarray = new Uint8Array(this.result);
          const pdf = await pdfjsLib.getDocument(typedarray).promise;
          let text = '';
          for (let i = 1; i <= pdf.numPages; i++) {
            const page = await pdf.getPage(i);
            const content = await page.getTextContent();
            text += content.items.map(item => item.str).join(' ') + '\n';
          }
          let parsed = parseQA(text);
          if (parsed.length > 0) {
            flashcards = [...flashcards, ...parsed].slice(0, 30);
            renderFlashcards();
            showToast('Extracted ' + parsed.length + ' cards!', 'success');
          } else { showToast('No Q&A pairs found', 'error'); }
        } catch(err) { showToast('PDF parse error', 'error'); }
      };
      reader.onerror = () => showToast('File read error', 'error');
      reader.readAsArrayBuffer(file);
    } catch(err) { showToast('PDF parser unavailable', 'error'); }
  } else {
    showToast('Reading Anki text file...', 'info');
    try {
      const reader = new FileReader();
      reader.onload = function() {
        const text = this.result;
        let parsed = parseAnkiText(text);
        if (parsed.length > 0) {
          flashcards = [...flashcards, ...parsed].slice(0, 30);
          renderFlashcards();
          showToast('Extracted ' + parsed.length + ' cards from Anki file!', 'success');
        } else {
          showToast('Could not extract cards. Ensure file has tab, semicolon, or comma separators.', 'error');
        }
      };
      reader.readAsText(file);
    } catch(e) {
      showToast('Error reading text file', 'error');
    }
  }
}

function parseAnkiText(text) {
  const cards = [];
  const lines = text.split(/\r?\n/);
  for (let line of lines) {
    line = line.trim();
    if (!line || line.startsWith('#') || line.startsWith('//')) continue;
    
    let parts = [];
    if (line.includes('\t')) {
      parts = line.split('\t');
    } else if (line.includes(';')) {
      parts = line.split(';');
    } else if (line.includes(',')) {
      parts = line.split(',');
    }
    
    if (parts.length >= 2) {
      let q = parts[0].trim();
      let a = parts[1].trim();
      if (q && a) {
        cards.push({
          q: q.substring(0, 39),
          a: a.substring(0, 39)
        });
      }
    }
  }
  return cards;
}

function parseQA(text) {
  let cards = [];
  const re = /(?:Q|Question):\s*(.*?)\s*(?:A|Answer):\s*([^\n\r?]+(?:\?[^\n\r]+)*)/gi;
  let m;
  while ((m = re.exec(text)) !== null) {
    let q = m[1].trim(), a = m[2].trim();
    if (q && a) cards.push({ q: q.substring(0,39), a: a.substring(0,39) });
  }
  if (cards.length === 0) {
    const sentences = text.split(/[.!\n\r]+/);
    for (let i = 0; i < sentences.length-1; i++) {
      let s = sentences[i].trim();
      if (s.endsWith('?') && s.length > 5) {
        let ans = sentences[i+1].trim();
        if (ans.length > 2 && ans.length < 100)
          cards.push({ q: s.substring(0,39), a: ans.substring(0,39) });
      }
    }
  }
  return cards;
}

window.onload = loadData;
</script>
</body>
</html>
)rawliteral";

#endif
