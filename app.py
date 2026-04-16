# ============================================================
#  app.py  —  TakeAway Management System  |  Flask Backend
# ============================================================

from flask import Flask, render_template, request, jsonify, session, redirect, url_for
import subprocess
import json
import os
import random
import time
from datetime import datetime

app = Flask(__name__)
app.secret_key = "takeaway_secret_key_2024"

# ── In-memory store (replace with DB later) ──────────────────
orders     = {}   # { token: order_dict }
menu_stock = {    # item availability
    "m1": True, "m2": True, "m3": True,
    "m4": True, "m5": False,"m6": True,
    "m7": True, "m8": True, "m9": True,
}

# ── Helper: call your compiled C backend ─────────────────────
def call_c_backend(action, payload):
    """
    Calls the compiled C program and passes JSON via stdin.
    Returns parsed JSON response from stdout.

    Build your C file first:
        gcc backend.c -o backend
    """
    try:
        c_input  = json.dumps({"action": action, **payload})
        result   = subprocess.run(
            ["./backend"],          # path to your compiled C binary
            input=c_input,
            capture_output=True,
            text=True,
            timeout=5
        )
        if result.returncode == 0 and result.stdout.strip():
            return json.loads(result.stdout)
        else:
            # C backend not compiled yet — return mock response
            return {"status": "ok", "source": "mock"}
    except (FileNotFoundError, subprocess.TimeoutExpired, json.JSONDecodeError):
        # Gracefully fall back if C binary is missing
        return {"status": "ok", "source": "mock"}


# ════════════════════════════════════════════════════════════
#   PAGE ROUTES
# ════════════════════════════════════════════════════════════

@app.route("/")
def index():
    """Landing page with Customer / Manager portals."""
    return render_template("index.html")


@app.route("/customer")
def customer():
    """Customer ordering dashboard."""
    return render_template("customer.html")


@app.route("/manager")
def manager():
    """Manager dashboard — requires simple session auth."""
    if not session.get("is_manager"):
        return redirect(url_for("manager_login"))
    return render_template("manager.html")


@app.route("/manager/login", methods=["GET", "POST"])
def manager_login():
    """
    Simple manager login.
    Default credentials  →  username: admin  |  password: hotel123
    Change these before going live!
    """
    if request.method == "POST":
        data     = request.get_json(silent=True) or {}
        username = data.get("username", "")
        password = data.get("password", "")

        if username == "admin" and password == "hotel123":
            session["is_manager"] = True
            return jsonify({"status": "ok", "redirect": "/manager"})
        return jsonify({"status": "error", "message": "Invalid credentials"}), 401

    return render_template("manager_login.html")


@app.route("/manager/logout")
def manager_logout():
    session.pop("is_manager", None)
    return redirect(url_for("index"))


# ════════════════════════════════════════════════════════════
#   API ROUTES
# ════════════════════════════════════════════════════════════

# ── POST /order ──────────────────────────────────────────────
@app.route("/order", methods=["POST"])
def place_order():
    """
    Receive a new order from customer.html.
    Payload  →  { token, items: [item_id, ...] }
    """
    data  = request.get_json()
    if not data:
        return jsonify({"status": "error", "message": "No data received"}), 400

    token = data.get("token") or f"#TK-{random.randint(100,999)}"
    items = data.get("items", [])

    if not items:
        return jsonify({"status": "error", "message": "Cart is empty"}), 400

    # Build order object
    order = {
        "token":      token,
        "items":      items,
        "status":     "pending",
        "priority":   len(items) <= 3,          # High priority if ≤ 3 items
        "timestamp":  datetime.now().isoformat(),
        "time_label": "Just now",
    }
    orders[token] = order

    # Pass to C backend for token assignment & priority handling
    c_response = call_c_backend("place_order", {"order": order})

    return jsonify({
        "status":   "ok",
        "token":    token,
        "priority": order["priority"],
        "c_result": c_response,
    })


# ── POST /update_status ───────────────────────────────────────
@app.route("/update_status", methods=["POST"])
def update_status():
    """
    Manager marks an order as ready → notifies customer.
    Payload  →  { token, status: 'ready' }
    """
    data   = request.get_json()
    token  = data.get("token")
    status = data.get("status", "ready")

    if token not in orders:
        # Token might not exist yet (opened manager directly)
        # Create a stub so the update still works
        orders[token] = {"token": token, "items": [], "status": status}
    else:
        orders[token]["status"]    = status
        orders[token]["ready_at"]  = datetime.now().isoformat()

    # Tell C backend to trigger notification logic
    c_response = call_c_backend("update_status", {
        "token":  token,
        "status": status
    })

    return jsonify({
        "status":   "ok",
        "token":    token,
        "c_result": c_response,
    })


# ── POST /update_stock ────────────────────────────────────────
@app.route("/update_stock", methods=["POST"])
def update_stock():
    """
    Manager toggles item availability.
    Payload  →  { id: 'm1', avail: true/false }
    """
    data  = request.get_json()
    item_id = data.get("id")
    avail   = data.get("avail", True)

    if item_id in menu_stock:
        menu_stock[item_id] = avail

    # Sync with C backend inventory
    c_response = call_c_backend("update_stock", {
        "item_id": item_id,
        "avail":   avail
    })

    return jsonify({
        "status":   "ok",
        "item_id":  item_id,
        "avail":    avail,
        "c_result": c_response,
    })


# ── GET /manager_view ─────────────────────────────────────────
@app.route("/manager_view")
def manager_view():
    """
    Returns all current orders + stock as JSON.
    Called by manager.html Refresh button.
    """
    # Fetch live data from C backend
    c_response = call_c_backend("get_all_orders", {})

    # Use C data if available, else use in-memory store
    if c_response.get("source") != "mock" and "orders" in c_response:
        order_list = c_response["orders"]
    else:
        order_list = list(orders.values())

    return jsonify({
        "status": "ok",
        "orders": order_list,
        "stock":  menu_stock,
    })


# ── GET /order_status/<token> ─────────────────────────────────
@app.route("/order_status/<token>")
def order_status(token):
    """
    Customer polls this route to check if their order is ready.
    customer.html can call this every 10s to auto-notify.
    """
    clean_token = token if token.startswith("#") else f"#{token}"
    order = orders.get(clean_token)

    if not order:
        return jsonify({"status": "not_found"}), 404

    return jsonify({
        "status":   order.get("status", "pending"),
        "token":    clean_token,
        "priority": order.get("priority", False),
    })


# ── GET /menu ─────────────────────────────────────────────────
@app.route("/menu")
def get_menu():
    """Returns menu with live stock status."""
    return jsonify({
        "status": "ok",
        "stock":  menu_stock,
    })


# ════════════════════════════════════════════════════════════
#   RUN
# ════════════════════════════════════════════════════════════

if __name__ == "__main__":
    print("\n" + "═"*50)
    print("  TakeAway System — Flask Server Starting")
    print("  URL   →  http://127.0.0.1:5000")
    print("  Admin →  username: admin  |  password: hotel123")
    print("═"*50 + "\n")
    app.run(debug=True, port=5000)

