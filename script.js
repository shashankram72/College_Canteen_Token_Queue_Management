
const nextTokenElement = document.getElementById("nextToken");
const waitingElement = document.getElementById("waiting");
const servedElement = document.getElementById("served");
const lastServedElement = document.getElementById("lastServed");

const queueElement = document.getElementById("queue");
const capacityElement = document.getElementById("capacity");
const messageElement = document.getElementById("message");

const addButton = document.getElementById("addButton");
const serveButton = document.getElementById("serveButton");

// Display a message
function showMessage(message) {
    messageElement.textContent = message;
}

// Get queue details from C server
async function updateQueue() {

    try {

        const response = await fetch("/api/state");

        if (!response.ok) {
            throw new Error("Server response error");
        }

        const data = await response.json();

        // Update statistics
        nextTokenElement.textContent =
            data.nextToken === 0 ? "---" : data.nextToken;

        waitingElement.textContent = data.count;

        servedElement.textContent = data.totalServed;

        lastServedElement.textContent =
            data.lastServed === 0 ? "---" : data.lastServed;

        capacityElement.textContent =
            data.count + " / " + data.capacity;

        // Update queue display
        queueElement.replaceChildren();

        if (data.queue.length === 0) {

            const emptyMessage = document.createElement("p");

            emptyMessage.className = "empty-message";

            emptyMessage.textContent =
                "No students are waiting.";

            queueElement.appendChild(emptyMessage);

        } else {

            data.queue.forEach((token, index) => {

                const item = document.createElement("div");

                item.className = "token-item";

                const label = document.createElement("span");

                label.textContent =
                    index === 0 ? "NEXT TO SERVE" : "WAITING";

                const number = document.createElement("strong");

                number.textContent = token;

                item.appendChild(label);
                item.appendChild(number);

                queueElement.appendChild(item);

            });

        }

        // Enable or disable buttons
        addButton.disabled =
            data.count >= data.capacity;

        serveButton.disabled =
            data.count === 0;

    } catch (error) {

        showMessage(
            "Unable to connect to the C server. Check that it is running."
        );

    }

}

// Add a token
async function addToken() {

    try {

        const response = await fetch("/api/add", {
            method: "POST"
        });

        if (!response.ok) {
            throw new Error("Request failed");
        }

        const data = await response.json();

        await updateQueue();

        showMessage(data.message);

    } catch (error) {

        showMessage("Unable to generate token.");

    }

}

// Serve the next student
async function serveToken() {

    try {

        const response = await fetch("/api/serve", {
            method: "POST"
        });

        if (!response.ok) {
            throw new Error("Request failed");
        }

        const data = await response.json();

        await updateQueue();

        showMessage(data.message);

    } catch (error) {

        showMessage("Unable to serve token.");

    }

}

// Reset queue
async function resetQueue() {

    const confirmed = confirm(
        "Are you sure you want to reset the queue?"
    );

    if (!confirmed) {
        return;
    }

    try {

        const response = await fetch("/api/reset", {
            method: "POST"
        });

        if (!response.ok) {
            throw new Error("Request failed");
        }

        const data = await response.json();

        await updateQueue();

        showMessage(data.message);

    } catch (error) {

        showMessage("Unable to reset the queue.");

    }

}

// Load queue information when page opens
updateQueue();
