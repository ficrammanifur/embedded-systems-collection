let currentTab = "chat"

function showTab(tab) {
  // Hide all tabs
  document.querySelectorAll(".tab-content").forEach((t) => t.classList.remove("active"))

  // Remove active state from all buttons
  document.querySelectorAll(".tab-btn").forEach((btn) => btn.classList.remove("active"))

  // Show selected tab
  document.getElementById(tab).classList.add("active")

  // Mark button as active
  document.querySelector(`[data-tab="${tab}"]`).classList.add("active")

  currentTab = tab
  if (tab === "dashboard") updateStatus()
}

function toggleTheme() {
  const theme = document.documentElement.getAttribute("data-theme") === "dark" ? "light" : "dark"
  document.documentElement.setAttribute("data-theme", theme)
  localStorage.setItem("theme", theme)
  updateThemeIcon(theme)
}

function updateThemeIcon(theme) {
  const icon = document.querySelector(".theme-icon")
  if (icon) {
    icon.textContent = theme === "dark" ? "☀️" : "🌙"
  }
}

function sendChat() {
  const msg = document.getElementById("message").value.trim()
  if (!msg) return

  fetch("/chat", {
    method: "POST",
    headers: { "Content-Type": "application/json" },
    body: JSON.stringify({ message: msg }),
  })
    .then((res) => res.json())
    .then((data) => {
      const log = document.getElementById("chat-log")

      // Add user message
      const userMsg = document.createElement("div")
      userMsg.className = "chat-message user"
      userMsg.innerHTML = `<p><strong>You:</strong></p><p>${escapeHtml(msg)}</p>`
      log.appendChild(userMsg)

      // Add AI response
      const aiMsg = document.createElement("div")
      aiMsg.className = "chat-message ai"
      aiMsg.innerHTML = `<p><strong>AI:</strong></p><p>${escapeHtml(data.reply)}</p>`
      log.appendChild(aiMsg)

      // Auto-scroll to bottom
      log.scrollTop = log.scrollHeight

      // Play audio if available
      if (data.audio_url) {
        document.getElementById("tts-player").src = data.audio_url + "?t=" + Date.now()
        document.getElementById("tts-player").play()
      }
    })
    .catch((err) => console.error("[v0] Chat error:", err))

  document.getElementById("message").value = ""
}

function sendCommand(cmd) {
  const payload = { command: cmd }
  if (cmd === "name") {
    payload.name = document.getElementById("name-input").value
  }

  fetch("/command", {
    method: "POST",
    headers: { "Content-Type": "application/json" },
    body: JSON.stringify(payload),
  })
    .then((res) => res.json())
    .then((data) => {
      if (data.success) alert("✓ Perintah berhasil dikirim!")
      else alert("✗ Perintah gagal!")
    })
    .catch((err) => console.error("[v0] Command error:", err))
}

function updateStatus() {
  fetch("/status")
    .then((res) => res.json())
    .then((data) => {
      const log = document.getElementById("status-log")
      log.innerHTML = ""
      data.statuses.forEach((status) => {
        const li = document.createElement("li")
        li.textContent = status
        log.appendChild(li)
      })
    })
    .catch((err) => console.error("[v0] Status update error:", err))
}

function escapeHtml(text) {
  const div = document.createElement("div")
  div.textContent = text
  return div.innerHTML
}

// Initialize
document.addEventListener("DOMContentLoaded", () => {
  const savedTheme = localStorage.getItem("theme")
  if (savedTheme) {
    document.documentElement.setAttribute("data-theme", savedTheme)
    updateThemeIcon(savedTheme)
  }
  showTab("chat")
  updateStatus()
})

// Polling every 1 second for dashboard tab
setInterval(() => {
  if (currentTab === "dashboard") updateStatus()
}, 1000)

