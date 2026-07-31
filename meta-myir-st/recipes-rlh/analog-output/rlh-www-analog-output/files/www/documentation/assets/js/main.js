// ============================================================
// ACTIVE TOC HIGHLIGHTING
// ============================================================
function updateActiveLink() {
    const sections = document.querySelectorAll('.chapter');
    const navLinks = document.querySelectorAll('.sidebar ul li a');
    let currentSection = '';
    const scrollPosition = window.scrollY + 120;

    sections.forEach(section => {
        const sectionTop = section.offsetTop;
        const sectionHeight = section.offsetHeight;
        if (scrollPosition >= sectionTop && scrollPosition < sectionTop + sectionHeight) {
            currentSection = section.getAttribute('id');
        }
    });

    navLinks.forEach(link => {
        link.classList.remove('active');
        const href = link.getAttribute('href');
        if (href && href === '#' + currentSection) {
            link.classList.add('active');
        }
    });
}

// ============================================================
// OVERVIEW DASHBOARD FUNCTIONS
// ============================================================
let currentView = 'gauge';
let intervalId = null;

function switchView(view) {
    currentView = view;
    const gaugeBtn = document.getElementById('gaugeViewBtn');
    const tableBtn = document.getElementById('tableViewBtn');
    const gaugeView = document.getElementById('gaugeView');
    const tableView = document.getElementById('tableView');

    if (gaugeBtn && tableBtn && gaugeView && tableView) {
        gaugeBtn.classList.toggle('active', view === 'gauge');
        tableBtn.classList.toggle('active', view === 'table');
        gaugeView.classList.toggle('active', view === 'gauge');
        tableView.classList.toggle('active', view === 'table');
        localStorage.setItem('overviewViewPreference', view);
    }
}

function changeInterval() {
    const input = document.getElementById('updateInterval');
    if (!input) return;
    const newInterval = parseInt(input.value);
    if (!isNaN(newInterval) && newInterval >= 500) {
        startAutoRefresh(newInterval);
    } else {
        alert("Please enter a valid interval (minimum 500 ms).");
    }
}

function startAutoRefresh(interval) {
    if (intervalId) clearInterval(intervalId);
    refreshAllStatus();
    intervalId = setInterval(refreshAllStatus, interval);
}

function refreshAllStatus() {
    const inputs = document.querySelectorAll('.overview-item');
    inputs.forEach((item, index) => {
        const isOn = Math.random() > 0.4;
        const strip = item.querySelector('.channel-strip');
        const badge = item.querySelector('.status-badge');

        item.classList.toggle('on', isOn);
        item.classList.toggle('off', !isOn);
        if (strip) {
            strip.classList.toggle('on', isOn);
            strip.classList.toggle('off', !isOn);
        }
        if (badge) {
            badge.innerHTML = isOn ?
                '<i class="fas fa-check-circle"></i> ON' :
                '<i class="fas fa-times-circle"></i> OFF';
        }
    });
}

function loadViewPreference() {
    const savedView = localStorage.getItem('overviewViewPreference');
    if (savedView) {
        switchView(savedView);
    }
}

// ============================================================
// INITIALIZATION
// ============================================================
document.addEventListener('DOMContentLoaded', function() {
    loadViewPreference();
    startAutoRefresh(2000);
    updateActiveLink();
});

window.addEventListener('scroll', updateActiveLink);

// Re-run after any dynamic content changes
document.addEventListener('DOMContentLoaded', function() {
    // Ensure sidebar links work across pages
    document.querySelectorAll('.sidebar ul li a').forEach(link => {
        link.addEventListener('click', function(e) {
            const href = this.getAttribute('href');
            if (href && href.startsWith('#')) {
                e.preventDefault();
                const target = document.querySelector(href);
                if (target) {
                    target.scrollIntoView({ behavior: 'smooth' });
                }
            }
        });
    });
});