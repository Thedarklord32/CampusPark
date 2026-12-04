'use strict';

const STORAGE_KEY = 'campuspark_web_v1';
const MAX_HISTORY = 500;
const PAGE_TITLES = {
  dashboard: 'Panel principal', mapa: 'Mapa del estacionamiento', ingreso: 'Registrar ingreso',
  salida: 'Registrar salida', buscar: 'Buscar vehículo', mantenimiento: 'Administrar mantenimiento',
  ocupacion: 'Estado de ocupación', historial: 'Historial de salidas', ranking: 'Ranking de cobros',
  cierre: 'Cierre del día', configuracion: 'Configuración'
};

let currentView = 'dashboard';
let data = loadData();

function createInitialData() {
  const config = { floors: 2, spacesPerFloor: 3 };
  return { version: 1, config, spots: createSpots(config), activeVehicles: [], history: [], updatedAt: new Date().toISOString() };
}
function createSpots(config) {
  const spots = [];
  for (let floor = 1; floor <= config.floors; floor++) {
    for (let space = 1; space <= config.spacesPerFloor; space++) {
      spots.push({ floor, space, status: 'free', plate: '', entryTime: '' });
    }
  }
  return spots;
}
function loadData() {
  try {
    const raw = localStorage.getItem(STORAGE_KEY);
    if (!raw) return createInitialData();
    const parsed = JSON.parse(raw);
    if (!parsed || !parsed.config || !Array.isArray(parsed.spots) || !Array.isArray(parsed.activeVehicles) || !Array.isArray(parsed.history)) return createInitialData();
    return parsed;
  } catch (error) {
    console.warn('No se pudieron cargar los datos guardados:', error);
    return createInitialData();
  }
}
function saveData() {
  data.updatedAt = new Date().toISOString();
  localStorage.setItem(STORAGE_KEY, JSON.stringify(data));
}
function esc(value) {
  return String(value ?? '').replace(/[&<>"']/g, ch => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;' }[ch]));
}
function money(value) { return `Bs ${Number(value || 0).toFixed(2).replace(/\.00$/, '')}`; }
function fmtDate(value) {
  if (!value) return '—';
  return new Date(value).toLocaleString('es-BO', { day: '2-digit', month: 'short', year: 'numeric', hour: '2-digit', minute: '2-digit' });
}
function totalSpots() { return data.config.floors * data.config.spacesPerFloor; }
function countStatus(status) { return data.spots.filter(s => s.status === status).length; }
function occupancyPercent() {
  const operational = totalSpots() - countStatus('maintenance');
  return operational > 0 ? (countStatus('occupied') / operational) * 100 : 0;
}
function findSpot(floor, space) { return data.spots.find(s => s.floor === Number(floor) && s.space === Number(space)); }
function findActive(plate) { return data.activeVehicles.find(v => v.plate === normalizePlate(plate)); }
function normalizePlate(value) { return String(value || '').trim().toUpperCase(); }
function validPlate(value) { return /^[A-Z0-9]{5,8}$/.test(normalizePlate(value)); }
function timeToMinutes(value) {
  if (!/^([01]\d|2[0-3]):([0-5]\d)$/.test(value || '')) return null;
  const [h, m] = value.split(':').map(Number);
  return h * 60 + m;
}
function durationBetween(start, end) {
  let duration = end - start;
  if (duration < 0) duration += 1440;
  return duration;
}
// Reglas del programa C++: primera hora o fracción Bs 5; cada hora adicional iniciada Bs 3.
function calculateCharge(duration) {
  const billedHours = Math.ceil(duration / 60);
  return billedHours <= 0 ? 0 : 5 + (billedHours - 1) * 3;
}
function durationText(minutes) {
  const h = Math.floor(minutes / 60), m = minutes % 60;
  if (h === 0) return `${m} min`;
  if (m === 0) return `${h} h`;
  return `${h} h ${m} min`;
}
function showToast(message, type = 'success') {
  const host = document.getElementById('toast-container');
  const el = document.createElement('div');
  el.className = `toast ${type}`;
  el.textContent = message;
  host.appendChild(el);
  setTimeout(() => el.remove(), 3300);
}
function navigate(view) {
  if (!PAGE_TITLES[view]) return;
  currentView = view;
  document.querySelectorAll('.nav-item[data-view]').forEach(btn => btn.classList.toggle('active', btn.dataset.view === view));
  document.getElementById('page-title').textContent = PAGE_TITLES[view];
  document.getElementById('sidebar').classList.remove('open');
  render();
  window.scrollTo({ top: 0, behavior: 'smooth' });
}
function pageIntro(title, description, actions = '') {
  return `<div class="page-intro"><div><h2>${title}</h2><p>${description}</p></div><div class="intro-actions">${actions}</div></div>`;
}
function statCard(label, value, note, icon, color = 'blue') {
  const colors = {
    blue: ['#203d60', '#9bc9ff', 'rgba(96,165,250,.10)'],
    green: ['#174638', '#6ee7b7', 'rgba(52,211,153,.10)'],
    yellow: ['#4b3c20', '#fcd34d', 'rgba(251,191,36,.10)'],
    purple: ['#3d315f', '#c4b5fd', 'rgba(167,139,250,.10)']
  }[color];
  return `<article class="stat-card" style="--icon-bg:${colors[0]};--icon-color:${colors[1]};--glow:${colors[2]}"><div class="stat-top"><span>${label}</span><span class="stat-icon">${icon}</span></div><div class="stat-value">${value}</div><div class="stat-note">${note}</div></article>`;
}
function statusPill(status) {
  const labels = { free: 'Libre', occupied: 'Ocupada', maintenance: 'Mantenimiento' };
  return `<span class="status-pill pill-${status}">${labels[status] || status}</span>`;
}
function renderDashboard() {
  const free = countStatus('free'), occupied = countStatus('occupied'), maintenance = countStatus('maintenance');
  const revenue = data.history.reduce((sum, item) => sum + item.charge, 0);
  const floorRows = Array.from({ length: data.config.floors }, (_, i) => {
    const floor = i + 1;
    const used = data.spots.filter(s => s.floor === floor && s.status === 'occupied').length;
    const oper = data.spots.filter(s => s.floor === floor && s.status !== 'maintenance').length;
    const pct = oper ? used / oper * 100 : 0;
    return `<div class="floor-summary"><div class="floor-name">Piso ${floor}</div><div class="progress-track"><div class="progress-fill" style="width:${pct}%"></div></div><div class="floor-count">${used} / ${oper} ocupadas</div></div>`;
  }).join('');
  const recent = [...data.history].slice(-5).reverse();
  const recentRows = recent.length ? recent.map(item => `<tr><td class="plate">${esc(item.plate)}</td><td>Piso ${item.floor} · Plaza ${item.space}</td><td>${item.exitTime}</td><td><strong>${money(item.charge)}</strong></td></tr>`).join('') : `<tr><td colspan="4"><div class="empty-state"><div class="empty-icon">▧</div>Aún no hay salidas registradas</div></td></tr>`;
  return `${pageIntro('Resumen general', 'Monitorea el estacionamiento y las operaciones de CampusPark.', `<button class="btn btn-secondary" data-go="mapa">Ver mapa ↗</button><button class="btn btn-primary" data-go="ingreso">＋ Registrar ingreso</button>`)}
    <div class="stats-grid">
      ${statCard('VEHÍCULOS ACTIVOS', occupied, `${free} plazas libres`, '▣', 'blue')}
      ${statCard('PLAZAS DISPONIBLES', free, `${maintenance} en mantenimiento`, '▤', 'green')}
      ${statCard('OCUPACIÓN ACTUAL', `${occupancyPercent().toFixed(1)}%`, `${totalSpots()} plazas en total`, '◫', 'yellow')}
      ${statCard('RECAUDACIÓN ACUMULADA', money(revenue), `${data.history.length} salidas registradas`, 'Bs', 'purple')}
    </div>
    <div class="dashboard-grid">
      <section class="panel"><div class="panel-header"><div><h3 class="panel-title">Ocupación por piso</h3><div class="panel-subtitle">Distribución de vehículos en cada nivel</div></div><button class="link-button" data-go="ocupacion">Ver detalles ↗</button></div><div class="floor-summary-list">${floorRows}</div></section>
      <section class="panel"><div class="panel-header"><div><h3 class="panel-title">Accesos rápidos</h3><div class="panel-subtitle">Operaciones frecuentes</div></div></div><div class="quick-grid">
        <button class="quick-action" data-go="ingreso"><span>＋</span><strong>Registrar ingreso</strong><small>Ingresar un vehículo</small></button>
        <button class="quick-action" data-go="salida"><span>↗</span><strong>Registrar salida</strong><small>Calcular el cobro</small></button>
        <button class="quick-action" data-go="buscar"><span>⌕</span><strong>Buscar placa</strong><small>Localizar un vehículo</small></button>
        <button class="quick-action" data-go="mantenimiento"><span>⚙</span><strong>Mantenimiento</strong><small>Gestionar plazas</small></button>
      </div></section>
    </div>
    <section class="panel"><div class="panel-header"><div><h3 class="panel-title">Últimas salidas</h3><div class="panel-subtitle">Movimientos registrados recientemente</div></div><button class="link-button" data-go="historial">Ver historial completo ↗</button></div><div class="table-wrap"><table class="data-table"><thead><tr><th>PLACA</th><th>UBICACIÓN</th><th>HORA SALIDA</th><th>COBRO</th></tr></thead><tbody>${recentRows}</tbody></table></div></section>`;
}
function renderMap() {
  let floors = '';
  for (let floor = 1; floor <= data.config.floors; floor++) {
    const spots = data.spots.filter(s => s.floor === floor);
    const counts = { free: spots.filter(s => s.status === 'free').length, occupied: spots.filter(s => s.status === 'occupied').length, maintenance: spots.filter(s => s.status === 'maintenance').length };
    floors += `<section class="panel map-floor"><div class="floor-heading"><h3>Piso ${floor}</h3><span>${counts.free} libres · ${counts.occupied} ocupadas · ${counts.maintenance} mantenimiento</span></div><div class="parking-grid">${spots.map(spot => {
      const icon = spot.status === 'free' ? '✓' : spot.status === 'occupied' ? '●' : '⚙';
      const detail = spot.status === 'occupied' ? `Placa ${esc(spot.plate)}` : spot.status === 'maintenance' ? 'Fuera de servicio' : 'Disponible';
      const action = spot.status === 'free' ? `<button data-spot-action="entry" data-floor="${floor}" data-space="${spot.space}">Asignar vehículo</button>` : spot.status === 'occupied' ? `<button data-spot-action="exit" data-plate="${esc(spot.plate)}">Registrar salida</button>` : `<button data-spot-action="maintenance" data-floor="${floor}" data-space="${spot.space}">Habilitar plaza</button>`;
      return `<article class="spot-card ${spot.status}"><div class="spot-top"><span class="spot-number">P${floor} · ${String(spot.space).padStart(2, '0')}</span><span class="spot-symbol">${icon}</span></div><div><div class="spot-label">${statusPill(spot.status)}</div><div class="spot-detail">${detail}</div></div><div class="spot-actions">${action}</div></article>`;
    }).join('')}</div></section>`;
  }
  return `${pageIntro('Mapa del estacionamiento', 'Visualiza en tiempo real el estado de cada plaza. Selecciona una acción para operar.', `<button class="btn btn-secondary" data-go="mantenimiento">⚙ Mantenimiento</button>`)}
    <div class="notice">Estados: <strong style="color:#5ee0b2">● Libre</strong> · <strong style="color:#ff9bad">● Ocupada</strong> · <strong style="color:#f8cb65">● Mantenimiento</strong>. La distribución actual es de ${data.config.floors} pisos y ${data.config.spacesPerFloor} plazas por piso.</div>${floors}`;
}
function renderEntry() {
  const floors = Array.from({ length: data.config.floors }, (_, i) => `<option value="${i + 1}">Piso ${i + 1}</option>`).join('');
  const free = countStatus('free');
  return `${pageIntro('Registrar ingreso', 'Registra la placa, ubicación y hora de entrada del vehículo.')}
    ${free === 0 ? '<div class="notice warning">No hay plazas libres disponibles. Habilita una plaza o espera a que se registre una salida.</div>' : ''}
    <div class="form-layout"><section class="panel form-panel"><form id="entry-form"><div class="form-grid">
      <div class="field full"><label for="entry-plate">Placa del vehículo</label><input id="entry-plate" name="plate" placeholder="Ej. ABC123" maxlength="8" autocomplete="off" required ${free === 0 ? 'disabled' : ''}/><span class="field-hint">Entre 5 y 8 caracteres alfanuméricos. Se guardará en mayúsculas.</span></div>
      <div class="field"><label for="entry-floor">Piso</label><select id="entry-floor" name="floor" ${free === 0 ? 'disabled' : ''}>${floors}</select></div>
      <div class="field"><label for="entry-space">Plaza disponible</label><select id="entry-space" name="space" ${free === 0 ? 'disabled' : ''}></select></div>
      <div class="field full"><label for="entry-time">Hora de ingreso</label><input id="entry-time" name="time" type="time" value="08:00" required ${free === 0 ? 'disabled' : ''}/></div>
    </div><div class="form-actions"><button class="btn btn-primary" type="submit" ${free === 0 ? 'disabled' : ''}>＋ Confirmar ingreso</button><button class="btn btn-ghost" type="reset">Limpiar</button></div></form></section>
    <aside class="panel info-panel"><h3>Antes de registrar</h3><p>Verifica que la placa y la plaza seleccionada sean correctas. El sistema evitará placas duplicadas y ubicaciones no disponibles.</p><div class="info-list"><div class="info-row"><span class="info-bullet">1</span><span><strong>Validación de placa</strong><br/>No se permite registrar dos veces el mismo vehículo activo.</span></div><div class="info-row"><span class="info-bullet">2</span><span><strong>Disponibilidad</strong><br/>Solo se pueden asignar plazas libres.</span></div><div class="info-row"><span class="info-bullet">3</span><span><strong>Persistencia</strong><br/>El registro se guarda automáticamente en este navegador.</span></div></div><div class="divider"></div><div class="metric-mini"><small>Plazas libres actualmente</small><strong>${free} / ${totalSpots()}</strong></div></aside></div>`;
}
function renderExit() {
  const options = data.activeVehicles.map(v => `<option value="${esc(v.plate)}">${esc(v.plate)} · Piso ${v.floor}, Plaza ${v.space} · Entrada ${v.entryTime}</option>`).join('');
  const disabled = data.activeVehicles.length === 0;
  return `${pageIntro('Registrar salida', 'Registra la hora de salida y calcula automáticamente el importe a cobrar.')}
    ${disabled ? '<div class="notice">No hay vehículos estacionados en este momento. Registra primero un ingreso para poder procesar una salida.</div>' : ''}
    <div class="form-layout"><section class="panel form-panel"><form id="exit-form"><div class="form-grid">
      <div class="field full"><label for="exit-plate">Vehículo estacionado</label><select id="exit-plate" name="plate" required ${disabled ? 'disabled' : ''}><option value="">Selecciona una placa</option>${options}</select></div>
      <div class="field full"><label for="exit-time">Hora de salida</label><input id="exit-time" name="time" type="time" value="09:00" required ${disabled ? 'disabled' : ''}/><span class="field-hint">Si la salida es después de medianoche, el sistema la interpretará como el día siguiente.</span></div>
    </div><div id="exit-preview" class="notice" style="margin-top:15px">Selecciona un vehículo para ver su ubicación y hora de ingreso.</div><div class="form-actions"><button class="btn btn-primary" type="submit" ${disabled ? 'disabled' : ''}>↗ Confirmar salida y cobrar</button></div></form></section>
    <aside class="panel info-panel"><h3>Tarifa del estacionamiento</h3><p>La aplicación conserva la regla de cobro del programa C++.</p><div class="info-list"><div class="info-row"><span class="info-bullet">Bs</span><span><strong>Bs 5</strong><br/>Primera hora o fracción.</span></div><div class="info-row"><span class="info-bullet">+</span><span><strong>Bs 3</strong><br/>Por cada hora adicional iniciada.</span></div></div><div class="divider"></div><div class="field-hint">Ejemplos: 30 minutos = Bs 5 · 70 minutos = Bs 8 · 130 minutos = Bs 11.</div></aside></div>`;
}
function renderSearch() {
  return `${pageIntro('Buscar vehículo', 'Consulta si una placa está estacionada o revisa sus salidas anteriores.')}
    <section class="panel form-panel"><form id="search-form" class="search-bar"><input id="search-plate" placeholder="Escribe una placa, por ejemplo ABC123" maxlength="8" autocomplete="off"/><button class="btn btn-primary" type="submit">⌕ Buscar</button></form><div id="search-results" class="search-result"><div class="empty-state"><div class="empty-icon">⌕</div>Ingresa una placa para consultar el sistema.</div></div></section>`;
}
function renderMaintenance() {
  const rows = data.spots.map(s => `<tr><td><strong>Piso ${s.floor}</strong></td><td>Plaza ${s.space}</td><td>${statusPill(s.status)}</td><td>${s.status === 'occupied' ? `<span class="muted">${esc(s.plate)} · No modificable</span>` : s.status === 'free' ? `<button class="btn btn-secondary btn-sm" data-maintenance="on" data-floor="${s.floor}" data-space="${s.space}">Activar</button>` : `<button class="btn btn-secondary btn-sm" data-maintenance="off" data-floor="${s.floor}" data-space="${s.space}">Desactivar</button>`}</td></tr>`).join('');
  return `${pageIntro('Administrar mantenimiento', 'Bloquea temporalmente plazas o vuelve a habilitarlas.')}
    <div class="notice warning">No se puede activar ni desactivar el mantenimiento de una plaza que está ocupada por un vehículo.</div>
    <section class="panel"><div class="panel-header"><div><h3 class="panel-title">Estado de todas las plazas</h3><div class="panel-subtitle">${countStatus('maintenance')} plazas fuera de servicio</div></div></div><div class="table-wrap"><table class="data-table"><thead><tr><th>PISO</th><th>PLAZA</th><th>ESTADO</th><th>ACCIÓN</th></tr></thead><tbody>${rows}</tbody></table></div></section>`;
}
function renderOccupancy() {
  const free = countStatus('free'), occupied = countStatus('occupied'), maintenance = countStatus('maintenance'), operational = totalSpots() - maintenance;
  const floorBars = Array.from({ length: data.config.floors }, (_, i) => {
    const floor = i + 1, occ = data.spots.filter(s => s.floor === floor && s.status === 'occupied').length;
    const oper = data.spots.filter(s => s.floor === floor && s.status !== 'maintenance').length;
    const pct = oper ? occ / oper * 100 : 0;
    return `<div class="bar-row"><div class="bar-label">Piso ${floor}</div><div class="bar-track"><div class="bar-fill" style="width:${pct}%"></div></div><div class="bar-value">${occ}/${oper}</div></div>`;
  }).join('');
  const perFloor = Array.from({ length: data.config.floors }, (_, i) => { const n = data.spots.filter(s => s.floor === i + 1 && s.status === 'occupied').length; return { floor: i + 1, n }; });
  const busiest = perFloor.reduce((a, b) => b.n > a.n ? b : a, perFloor[0] || { floor: 1, n: 0 });
  return `${pageIntro('Estado de ocupación', 'Resumen de disponibilidad y uso de la capacidad del estacionamiento.')}
    <div class="metric-row"><div class="metric-mini"><small>Plazas totales</small><strong>${totalSpots()}</strong></div><div class="metric-mini"><small>Plazas operativas</small><strong>${operational}</strong></div><div class="metric-mini"><small>Porcentaje de ocupación</small><strong>${occupancyPercent().toFixed(2)}%</strong></div></div>
    <div class="dashboard-grid"><section class="panel"><div class="panel-header"><div><h3 class="panel-title">Distribución por piso</h3><div class="panel-subtitle">Vehículos activos por nivel</div></div></div><div class="bar-chart">${floorBars}</div></section><section class="panel"><div class="panel-header"><div><h3 class="panel-title">Resumen de plazas</h3><div class="panel-subtitle">Estado general del estacionamiento</div></div></div><div class="summary-grid" style="grid-template-columns:1fr 1fr;margin:0"><div class="summary-card"><small>Libres</small><strong style="color:#5ee0b2">${free}</strong></div><div class="summary-card"><small>Ocupadas</small><strong style="color:#ff9bad">${occupied}</strong></div><div class="summary-card"><small>Mantenimiento</small><strong style="color:#f8cb65">${maintenance}</strong></div><div class="summary-card"><small>Piso más ocupado</small><strong>${busiest.floor}</strong></div></div></section></div>`;
}
function renderHistory() {
  const rows = [...data.history].reverse().map((item, index) => `<tr><td>${data.history.length - index}</td><td class="plate">${esc(item.plate)}</td><td>Piso ${item.floor} · Plaza ${item.space}</td><td>${item.entryTime}</td><td>${item.exitTime}</td><td>${durationText(item.durationMinutes)}</td><td><strong>${money(item.charge)}</strong></td></tr>`).join('');
  return `${pageIntro('Historial de salidas', 'Consulta todos los vehículos que completaron su estadía.')}
    <section class="panel"><div class="panel-header"><div><h3 class="panel-title">Salidas registradas</h3><div class="panel-subtitle">Total: ${data.history.length} registros</div></div><span class="status-pill pill-free">${money(data.history.reduce((s, x) => s + x.charge, 0))} recaudados</span></div><div class="table-wrap"><table class="data-table"><thead><tr><th>#</th><th>PLACA</th><th>UBICACIÓN</th><th>ENTRADA</th><th>SALIDA</th><th>DURACIÓN</th><th>COBRO</th></tr></thead><tbody>${rows || `<tr><td colspan="7"><div class="empty-state"><div class="empty-icon">▧</div>No hay salidas registradas todavía.</div></td></tr>`}</tbody></table></div></section>`;
}
function renderRanking() {
  const ranked = [...data.history].sort((a, b) => b.charge - a.charge || b.durationMinutes - a.durationMinutes).slice(0, 5);
  const items = ranked.map((item, i) => `<div class="ranking-item"><div class="rank-number">${i + 1}</div><div class="rank-main"><strong>${esc(item.plate)}</strong><small>Piso ${item.floor} · Plaza ${item.space} · ${durationText(item.durationMinutes)}</small></div><div class="rank-amount">${money(item.charge)}</div></div>`).join('');
  return `${pageIntro('Ranking de cobros', 'Las cinco salidas con mayor importe registrado.')}
    <section class="panel"><div class="panel-header"><div><h3 class="panel-title">Mayores cobros</h3><div class="panel-subtitle">Ordenados de mayor a menor importe</div></div><span class="status-pill pill-free">${ranked.length} registros</span></div><div class="ranking-list">${items || `<div class="empty-state"><div class="empty-icon">↗</div>No hay salidas para generar el ranking.</div>`}</div></section>`;
}
function renderClose() {
  const total = data.history.reduce((s, x) => s + x.charge, 0);
  const totalDuration = data.history.reduce((s, x) => s + x.durationMinutes, 0);
  const avg = data.history.length ? totalDuration / data.history.length : 0;
  const perFloor = Array.from({ length: data.config.floors }, (_, i) => data.history.filter(x => x.floor === i + 1).length);
  const max = Math.max(0, ...perFloor), busiest = Math.max(0, perFloor.indexOf(max) + 1);
  const activeRows = data.activeVehicles.map(v => `<tr><td class="plate">${esc(v.plate)}</td><td>Piso ${v.floor}</td><td>Plaza ${v.space}</td><td>${v.entryTime}</td></tr>`).join('');
  return `${pageIntro('Cierre del día', 'Resumen de recaudación, salidas y vehículos que continúan estacionados.', `<button class="btn btn-secondary" id="export-report">↓ Exportar resumen</button>`)}
    ${data.activeVehicles.length ? `<div class="notice warning">Atención: quedan ${data.activeVehicles.length} vehículo(s) estacionados. El cierre no los elimina ni libera sus plazas.</div>` : `<div class="notice success">No quedan vehículos estacionados. El estacionamiento está vacío.</div>`}
    <div class="summary-grid"><div class="summary-card"><small>Total recaudado</small><strong>${money(total)}</strong></div><div class="summary-card"><small>Cantidad de salidas</small><strong>${data.history.length}</strong></div><div class="summary-card"><small>Duración promedio</small><strong>${data.history.length ? durationText(Math.round(avg)) : '—'}</strong></div><div class="summary-card"><small>Piso con más salidas</small><strong>${data.history.length ? `Piso ${busiest}` : '—'}</strong></div></div>
    <section class="panel"><div class="panel-header"><div><h3 class="panel-title">Vehículos que permanecen estacionados</h3><div class="panel-subtitle">Estos vehículos no se incluyen en la recaudación hasta registrar su salida.</div></div></div><div class="table-wrap"><table class="data-table"><thead><tr><th>PLACA</th><th>PISO</th><th>PLAZA</th><th>HORA DE ENTRADA</th></tr></thead><tbody>${activeRows || `<tr><td colspan="4"><div class="empty-state">No quedan vehículos estacionados.</div></td></tr>`}</tbody></table></div></section>`;
}
function renderSettings() {
  return `${pageIntro('Configuración', 'Administra la capacidad del estacionamiento y tus respaldos de información.')}
    <div class="settings-grid"><section class="panel form-panel"><h3 class="panel-title">Capacidad del estacionamiento</h3><p class="panel-subtitle" style="margin:6px 0 17px">La versión original permite de 2 a 4 pisos y de 3 a 10 plazas por piso.</p><form id="settings-form"><div class="form-grid"><div class="field"><label for="config-floors">Cantidad de pisos</label><select id="config-floors"><option value="2">2 pisos</option><option value="3">3 pisos</option><option value="4">4 pisos</option></select></div><div class="field"><label for="config-spaces">Plazas por piso</label><select id="config-spaces">${Array.from({length:8},(_,i)=>`<option value="${i+3}">${i+3} plazas</option>`).join('')}</select></div></div><div class="form-actions"><button class="btn btn-primary" type="submit">Guardar configuración</button></div><div class="setting-note">Para cambiar la capacidad, primero debes dejar el estacionamiento sin vehículos activos. El historial de salidas se conservará.</div></form>
    <div class="divider"></div><div class="metric-row" style="grid-template-columns:1fr 1fr;margin:0"><div class="metric-mini"><small>Pisos configurados</small><strong>${data.config.floors}</strong></div><div class="metric-mini"><small>Plazas totales</small><strong>${totalSpots()}</strong></div></div></section>
    <section class="panel form-panel"><h3 class="panel-title">Respaldo de datos</h3><p class="panel-subtitle" style="margin:6px 0 17px">Exporta una copia o restaura un respaldo previamente descargado.</p><button class="btn btn-secondary" id="export-backup">↓ Descargar respaldo JSON</button><div class="divider"></div><div class="field"><label for="restore-file">Restaurar desde archivo</label><input type="file" id="restore-file" accept="application/json,.json"/><span class="field-hint">La restauración reemplazará los datos actuales del navegador.</span></div><div class="form-actions"><button class="btn btn-danger" id="reset-data" type="button">Reiniciar datos</button></div><div class="setting-note">Los datos se almacenan localmente en este navegador. Para compartirlos con otro equipo, exporta un respaldo y envíalo.</div></section></div>`;
}
function render() {
  const root = document.getElementById('view-root');
  const renderers = { dashboard: renderDashboard, mapa: renderMap, ingreso: renderEntry, salida: renderExit, buscar: renderSearch, mantenimiento: renderMaintenance, ocupacion: renderOccupancy, historial: renderHistory, ranking: renderRanking, cierre: renderClose, configuracion: renderSettings };
  root.innerHTML = (renderers[currentView] || renderDashboard)();
  if (currentView === 'ingreso') updateEntrySpaces();
  if (currentView === 'salida') updateExitPreview();
  if (currentView === 'configuracion') {
    document.getElementById('config-floors').value = data.config.floors;
    document.getElementById('config-spaces').value = data.config.spacesPerFloor;
  }
}
function updateEntrySpaces() {
  const floorSelect = document.getElementById('entry-floor');
  const spaceSelect = document.getElementById('entry-space');
  if (!floorSelect || !spaceSelect) return;
  const floor = Number(floorSelect.value);
  const available = data.spots.filter(s => s.floor === floor && s.status === 'free');
  spaceSelect.innerHTML = available.length ? available.map(s => `<option value="${s.space}">Plaza ${s.space}</option>`).join('') : '<option value="">No hay plazas libres en este piso</option>';
}
function updateExitPreview() {
  const plate = document.getElementById('exit-plate')?.value;
  const preview = document.getElementById('exit-preview');
  if (!preview) return;
  const vehicle = findActive(plate);
  preview.innerHTML = vehicle ? `<strong>${esc(vehicle.plate)}</strong><br/>Ubicación: Piso ${vehicle.floor}, Plaza ${vehicle.space}<br/>Hora de entrada: ${vehicle.entryTime}` : 'Selecciona un vehículo para ver su ubicación y hora de ingreso.';
}
function registerEntry(form) {
  const plate = normalizePlate(form.get('plate'));
  const floor = Number(form.get('floor'));
  const space = Number(form.get('space'));
  const time = form.get('time');
  if (!validPlate(plate)) return showToast('La placa debe tener entre 5 y 8 caracteres alfanuméricos.', 'error');
  if (findActive(plate)) return showToast('Esta placa ya está estacionada.', 'error');
  if (timeToMinutes(time) === null) return showToast('Ingresa una hora válida.', 'error');
  const spot = findSpot(floor, space);
  if (!spot || spot.status !== 'free') return showToast('La plaza seleccionada ya no está disponible.', 'error');
  if (data.history.length + data.activeVehicles.length >= MAX_HISTORY) return showToast('Se alcanzó la capacidad máxima del historial.', 'error');
  spot.status = 'occupied'; spot.plate = plate; spot.entryTime = time;
  data.activeVehicles.push({ plate, floor, space, entryTime: time, entryMinutes: timeToMinutes(time), enteredAt: new Date().toISOString() });
  saveData();
  showToast(`Ingreso registrado: ${plate} · Piso ${floor}, plaza ${space}.`, 'success');
  navigate('mapa');
}
function registerExit(form) {
  const plate = normalizePlate(form.get('plate'));
  const time = form.get('time');
  const vehicle = findActive(plate);
  if (!vehicle) return showToast('No existe un vehículo activo con esa placa.', 'error');
  const exitMinutes = timeToMinutes(time);
  if (exitMinutes === null) return showToast('Ingresa una hora válida.', 'error');
  if (exitMinutes === vehicle.entryMinutes) return showToast('La hora de salida no puede ser igual a la entrada.', 'error');
  const duration = durationBetween(vehicle.entryMinutes, exitMinutes);
  const charge = calculateCharge(duration);
  data.history.push({ plate, floor: vehicle.floor, space: vehicle.space, entryTime: vehicle.entryTime, exitTime: time, durationMinutes: duration, charge, createdAt: new Date().toISOString() });
  const spot = findSpot(vehicle.floor, vehicle.space);
  if (spot) { spot.status = 'free'; spot.plate = ''; spot.entryTime = ''; }
  data.activeVehicles = data.activeVehicles.filter(v => v.plate !== plate);
  saveData();
  showToast(`Salida registrada. Cobro total: ${money(charge)}.`, 'success');
  navigate('historial');
}
function setMaintenance(floor, space, turnOn) {
  const spot = findSpot(floor, space);
  if (!spot) return;
  if (spot.status === 'occupied') return showToast('No puedes modificar una plaza ocupada.', 'error');
  if (turnOn && spot.status === 'maintenance') return showToast('La plaza ya está en mantenimiento.', 'error');
  if (!turnOn && spot.status === 'free') return showToast('La plaza ya está libre.', 'error');
  spot.status = turnOn ? 'maintenance' : 'free'; spot.plate = ''; spot.entryTime = '';
  saveData(); render();
  showToast(turnOn ? `Mantenimiento activado en piso ${floor}, plaza ${space}.` : `Plaza habilitada en piso ${floor}, plaza ${space}.`, 'success');
}
function showSearchResults(value) {
  const plate = normalizePlate(value);
  const host = document.getElementById('search-results');
  if (!host) return;
  if (!plate) { host.innerHTML = '<div class="empty-state">Escribe una placa para comenzar la búsqueda.</div>'; return; }
  const active = findActive(plate);
  const past = data.history.filter(item => item.plate.includes(plate)).reverse();
  let html = '';
  if (active) {
    html += `<div class="result-card"><div class="result-card-header"><div><span class="status-pill pill-occupied">Vehículo estacionado</span><h3 class="plate" style="font-size:18px;margin:10px 0 0">${esc(active.plate)}</h3></div><button class="btn btn-primary btn-sm" data-go="salida" data-prefill-plate="${esc(active.plate)}">Registrar salida</button></div><div class="result-grid"><div class="result-item"><small>Piso</small><strong>${active.floor}</strong></div><div class="result-item"><small>Plaza</small><strong>${active.space}</strong></div><div class="result-item"><small>Hora de ingreso</small><strong>${active.entryTime}</strong></div></div></div>`;
  }
  if (past.length) {
    html += `<section class="panel" style="margin-top:12px"><div class="panel-header"><div><h3 class="panel-title">Salidas anteriores</h3><div class="panel-subtitle">${past.length} coincidencia(s)</div></div></div><div class="table-wrap"><table class="data-table"><thead><tr><th>FECHA</th><th>UBICACIÓN</th><th>ENTRADA</th><th>SALIDA</th><th>DURACIÓN</th><th>COBRO</th></tr></thead><tbody>${past.map(item => `<tr><td>${fmtDate(item.createdAt)}</td><td>Piso ${item.floor} · Plaza ${item.space}</td><td>${item.entryTime}</td><td>${item.exitTime}</td><td>${durationText(item.durationMinutes)}</td><td><strong>${money(item.charge)}</strong></td></tr>`).join('')}</tbody></table></div></section>`;
  }
  if (!html) html = `<div class="empty-state"><div class="empty-icon">⌕</div>No se encontró la placa ${esc(plate)} en los vehículos activos ni en el historial.</div>`;
  host.innerHTML = html;
}
function exportJson(filename, object) {
  const blob = new Blob([JSON.stringify(object, null, 2)], { type: 'application/json' });
  const url = URL.createObjectURL(blob);
  const a = document.createElement('a'); a.href = url; a.download = filename; a.click(); URL.revokeObjectURL(url);
}
function exportCloseReport() {
  const total = data.history.reduce((s, x) => s + x.charge, 0);
  const duration = data.history.reduce((s, x) => s + x.durationMinutes, 0);
  const lines = [
    'CAMPUSPARK - RESUMEN DEL DÍA',
    `Generado: ${new Date().toLocaleString('es-BO')}`,
    `Total recaudado: ${money(total)}`,
    `Cantidad de salidas: ${data.history.length}`,
    `Duración promedio: ${data.history.length ? (duration / data.history.length).toFixed(2) : '0.00'} minutos`,
    `Vehículos aún estacionados: ${data.activeVehicles.length}`,
    '', 'VEHÍCULOS ACTIVOS',
    ...data.activeVehicles.map(v => `${v.plate} | Piso ${v.floor} | Plaza ${v.space} | Entrada ${v.entryTime}`),
    '', 'HISTORIAL DE SALIDAS',
    ...data.history.map(v => `${v.plate} | Piso ${v.floor} | Plaza ${v.space} | ${v.entryTime}-${v.exitTime} | ${v.durationMinutes} min | ${money(v.charge)}`)
  ];
  const blob = new Blob([lines.join('\n')], { type: 'text/plain;charset=utf-8' });
  const url = URL.createObjectURL(blob); const a = document.createElement('a'); a.href = url; a.download = 'campuspark_cierre_dia.txt'; a.click(); URL.revokeObjectURL(url);
}

// Eventos delegados para que funcionen también después de cambiar de sección.
document.addEventListener('click', event => {
  const nav = event.target.closest('[data-view]');
  if (nav) return navigate(nav.dataset.view);
  const go = event.target.closest('[data-go]');
  if (go) {
    const target = go.dataset.go;
    navigate(target);
    if (go.dataset.prefillPlate) {
      const select = document.getElementById('exit-plate');
      if (select) { select.value = go.dataset.prefillPlate; updateExitPreview(); }
    }
    return;
  }
  const spotAction = event.target.closest('[data-spot-action]');
  if (spotAction) {
    const action = spotAction.dataset.spotAction;
    if (action === 'entry') {
      navigate('ingreso');
      const floor = document.getElementById('entry-floor');
      if (floor) { floor.value = spotAction.dataset.floor; updateEntrySpaces(); const space = document.getElementById('entry-space'); if (space) space.value = spotAction.dataset.space; }
    } else if (action === 'exit') {
      navigate('salida');
      const select = document.getElementById('exit-plate');
      if (select) { select.value = spotAction.dataset.plate; updateExitPreview(); }
    } else if (action === 'maintenance') setMaintenance(spotAction.dataset.floor, spotAction.dataset.space, false);
    return;
  }
  const maint = event.target.closest('[data-maintenance]');
  if (maint) return setMaintenance(maint.dataset.floor, maint.dataset.space, maint.dataset.maintenance === 'on');
  if (event.target.id === 'export-backup') exportJson('campuspark_respaldo.json', data);
  if (event.target.id === 'export-report') exportCloseReport();
  if (event.target.id === 'reset-data') {
    if (confirm('¿Seguro que deseas reiniciar todos los datos? Esta acción eliminará vehículos activos e historial de este navegador.')) {
      data = createInitialData(); saveData(); navigate('dashboard'); showToast('Los datos de CampusPark fueron reiniciados.', 'success');
    }
  }
});

document.addEventListener('change', event => {
  if (event.target.id === 'entry-floor') updateEntrySpaces();
  if (event.target.id === 'exit-plate') updateExitPreview();
  if (event.target.id === 'restore-file') {
    const file = event.target.files?.[0];
    if (!file) return;
    const reader = new FileReader();
    reader.onload = () => {
      try {
        const restored = JSON.parse(reader.result);
        if (!restored.config || !Array.isArray(restored.spots) || !Array.isArray(restored.activeVehicles) || !Array.isArray(restored.history)) throw new Error('Formato inválido');
        if (!confirm('¿Restaurar este respaldo? Se reemplazarán los datos actuales.')) return;
        data = restored; saveData(); navigate('dashboard'); showToast('Respaldo restaurado correctamente.', 'success');
      } catch (error) { showToast('No se pudo restaurar: el archivo no es un respaldo válido de CampusPark.', 'error'); }
    };
    reader.readAsText(file);
  }
});

document.addEventListener('submit', event => {
  if (event.target.id === 'entry-form') { event.preventDefault(); registerEntry(new FormData(event.target)); }
  if (event.target.id === 'exit-form') { event.preventDefault(); registerExit(new FormData(event.target)); }
  if (event.target.id === 'search-form') { event.preventDefault(); showSearchResults(document.getElementById('search-plate').value); }
  if (event.target.id === 'settings-form') {
    event.preventDefault();
    if (data.activeVehicles.length) return showToast('No puedes cambiar la capacidad mientras haya vehículos estacionados.', 'error');
    const floors = Number(document.getElementById('config-floors').value);
    const spacesPerFloor = Number(document.getElementById('config-spaces').value);
    if (floors < 2 || floors > 4 || spacesPerFloor < 3 || spacesPerFloor > 10) return showToast('Configuración fuera de los límites permitidos.', 'error');
    if (!confirm(`¿Cambiar el estacionamiento a ${floors} pisos y ${spacesPerFloor} plazas por piso? El estado de las plazas se reiniciará, pero el historial se conservará.`)) return;
    data.config = { floors, spacesPerFloor }; data.spots = createSpots(data.config); saveData(); navigate('mapa'); showToast('Configuración actualizada correctamente.', 'success');
  }
});

document.getElementById('mobile-menu').addEventListener('click', () => document.getElementById('sidebar').classList.toggle('open'));
document.getElementById('current-date').textContent = new Date().toLocaleDateString('es-BO', { weekday: 'short', day: '2-digit', month: 'short', year: 'numeric' });
render();