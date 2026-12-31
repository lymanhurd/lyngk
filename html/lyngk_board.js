var lyngkModule = (function() {
  var my = {};
  // End points of the lines on the board, as [column, line] pairs.
  var lineSources = [
    [1, 3], [2, 0], [3, 1], [4, 0], [5, 1], [6, 0], [7, 3],
    [1, 3], [0, 6], [1, 7], [1, 9], [2, 10], [2, 12], [4, 12],
    [4, 0], [2, 0], [2, 2], [1, 3], [1, 5], [0, 6], [1, 9]
  ];
  var lineDestinations = [
    [1, 9], [2, 12], [3, 11], [4, 12], [5, 11], [6, 12], [7, 9],
    [4, 0], [6, 0], [6, 2], [7, 3], [7, 5], [8, 6], [7, 9],
    [7, 3], [8, 6], [7, 7], [7, 9], [6, 10], [6, 12], [4, 12]
  ];
  var xSpacing = Math.sqrt(3) * 25;
  var ySpacing = 25;
  var leftPadding = 25;
  // Leaves room for a stack of five on the top line.
  var topPadding = 50;
  var pieceRadius = 10;
  var stackSpacing = 5;
  // Intersections in the order Lyngk::PrintBoardJS writes them.
  var boardPosition = {
    A1: [0, 6],
    B1: [1, 9], B2: [1, 7], B3: [1, 5], B4: [1, 3],
    C1: [2, 12], C2: [2, 10], C3: [2, 8], C4: [2, 6], C5: [2, 4], C6: [2, 2], C7: [2, 0],
    D1: [3, 11], D2: [3, 9], D3: [3, 7], D4: [3, 5], D5: [3, 3], D6: [3, 1],
    E1: [4, 12], E2: [4, 10], E3: [4, 8], E4: [4, 6], E5: [4, 4], E6: [4, 2], E7: [4, 0],
    F1: [5, 11], F2: [5, 9], F3: [5, 7], F4: [5, 5], F5: [5, 3], F6: [5, 1],
    G1: [6, 12], G2: [6, 10], G3: [6, 8], G4: [6, 6], G5: [6, 4], G6: [6, 2], G7: [6, 0],
    H1: [7, 9], H2: [7, 7], H3: [7, 5], H4: [7, 3],
    I1: [8, 6]
  };
  var nodeList = Object.keys(boardPosition);
  var letterToFill = {
    'R': "red",
    'K': "black",
    'B': "blue",
    'I': "#ffffc8",
    'G': "green",
    'J': "gray"
  };
  // Every color a player can claim, which leaves out the joker.
  var claimableColors = ['R', 'K', 'B', 'I', 'G'];

  my.startUp = function() {
    drawBoard();
    drawClaimedColors();
  };

  // The text of a hidden element, or "" if the page does not have it.
  function readField(id) {
    var element = document.getElementById(id);
    return element ? element.textContent.trim() : "";
  }

  // Clears a canvas and returns its context, or null if the page does not have it.
  function clearCanvas(id) {
    var canvas = document.getElementById(id);
    if (!canvas) {
      return null;
    }
    var ctx = canvas.getContext("2d");
    ctx.clearRect(0, 0, canvas.width, canvas.height);
    return ctx;
  }

  // Converts a [column, line] pair to canvas coordinates.
  function toCanvas(point) {
    return [xSpacing * point[0] + leftPadding, ySpacing * point[1] + topPadding];
  }

  function drawBoard() {
    var ctx = clearCanvas("lyngkboard");
    if (!ctx) {
      return;
    }
    for (var i = 0; i < lineSources.length; i++) {
      drawLine(toCanvas(lineSources[i]), toCanvas(lineDestinations[i]), ctx);
    }
    drawStacks(readField("boardstring"), ctx);
    drawCoordinates(ctx);
  }

  function drawLine(from, to, ctx) {
    ctx.beginPath();
    ctx.moveTo(from[0], from[1]);
    ctx.lineTo(to[0], to[1]);
    ctx.stroke();
  }

  function drawGamePiece(xcenter, ycenter, letter, ctx) {
    ctx.beginPath();
    ctx.arc(xcenter, ycenter, pieceRadius, 0, 2 * Math.PI);
    ctx.fillStyle = letterToFill[letter];
    ctx.fill();
    ctx.stroke();
  }

  // Labels each intersection the way moves are written, e.g., b4.  The label goes
  // to the right, where it is clear of the lines and of any stack.
  function drawCoordinates(ctx) {
    ctx.font = "bold 12px sans-serif";
    ctx.textAlign = "left";
    ctx.textBaseline = "middle";
    ctx.fillStyle = "#444";
    for (var i = 0; i < nodeList.length; i++) {
      var center = toCanvas(boardPosition[nodeList[i]]);
      ctx.fillText(nodeList[i].toLowerCase(), center[0] + pieceRadius + 3, center[1]);
    }
  }

  // The board string lists each stack from bottom to top, with a | after each.
  function drawStacks(boardString, ctx) {
    var stacks = boardString.split('|');
    for (var i = 0; i < nodeList.length && i < stacks.length; i++) {
      var center = toCanvas(boardPosition[nodeList[i]]);
      for (var j = 0; j < stacks[i].length && stacks[i][j] != '-'; j++) {
        drawGamePiece(center[0], center[1] - j * stackSpacing, stacks[i][j], ctx);
      }
    }
  }

  // Draws each color with the player who claimed it, or with the unclaimed ones.
  function drawClaimedColors() {
    var claimed1 = readField("player1claimed");
    var claimed2 = readField("player2claimed");
    drawColors("player1canvas", claimed1, 28, 25, 29, 0);
    drawColors("player2canvas", claimed2, 28, 25, 29, 0);
    var unclaimed = claimableColors.filter(function(letter) {
      return (claimed1 + claimed2).indexOf(letter) == -1;
    });
    drawColors("unclaimedCanvas", unclaimed, 40, 62, 0, 62);
  }

  // Draws a row or column of pieces, starting at (x, y) and moving by (dx, dy).
  function drawColors(canvasId, letters, x, y, dx, dy) {
    var ctx = clearCanvas(canvasId);
    for (var i = 0; ctx && i < letters.length; i++) {
      drawGamePiece(x + i * dx, y + i * dy, letters[i], ctx);
    }
  }

  return my;
})();

window.onload = lyngkModule.startUp;
