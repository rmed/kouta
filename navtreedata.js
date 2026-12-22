/*
 @licstart  The following is the entire license notice for the JavaScript code in this file.

 The MIT License (MIT)

 Copyright (C) 1997-2020 by Dimitri van Heesch

 Permission is hereby granted, free of charge, to any person obtaining a copy of this software
 and associated documentation files (the "Software"), to deal in the Software without restriction,
 including without limitation the rights to use, copy, modify, merge, publish, distribute,
 sublicense, and/or sell copies of the Software, and to permit persons to whom the Software is
 furnished to do so, subject to the following conditions:

 The above copyright notice and this permission notice shall be included in all copies or
 substantial portions of the Software.

 THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING
 BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND
 NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM,
 DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.

 @licend  The above is the entire license notice for the JavaScript code in this file
*/
var NAVTREE =
[
  [ "Kouta", "index.html", [
    [ "Getting started", "docs-getting-started.html", [
      [ "Design at a glance", "index.html#autotoc_md0", null ],
      [ "Libraries", "index.html#autotoc_md1", null ],
      [ "Requirements", "index.html#autotoc_md2", null ],
      [ "Building", "index.html#autotoc_md3", null ],
      [ "Integrating into an application", "index.html#autotoc_md4", null ],
      [ "Documentation", "index.html#autotoc_md5", null ],
      [ "Testing", "index.html#autotoc_md6", null ],
      [ "Where to go next", "index.html#autotoc_md7", null ],
      [ "Project layout", "docs-getting-started.html#autotoc_md8", null ],
      [ "CMake integration", "docs-getting-started.html#autotoc_md9", null ],
      [ "Minimal application", "docs-getting-started.html#autotoc_md10", [
        [ "What just happened?", "docs-getting-started.html#autotoc_md11", null ]
      ] ],
      [ "Adding child components", "docs-getting-started.html#autotoc_md12", null ],
      [ "Integrating other libraries", "docs-getting-started.html#autotoc_md13", null ],
      [ "Next steps", "docs-getting-started.html#autotoc_md14", null ]
    ] ],
    [ "Async library", "docs-async.html", [
      [ "Architecture", "docs-async.html#autotoc_md15", null ],
      [ "Context", "docs-async.html#autotoc_md16", null ],
      [ "Component", "docs-async.html#autotoc_md17", [
        [ "Constructing a component", "docs-async.html#autotoc_md18", null ],
        [ "Posting work", "docs-async.html#autotoc_md19", null ],
        [ "Ownership and lifetime", "docs-async.html#autotoc_md20", null ],
        [ "Posting from another event loop", "docs-async.html#autotoc_md21", null ]
      ] ],
      [ "Root", "docs-async.html#autotoc_md22", null ],
      [ "Branch", "docs-async.html#autotoc_md23", null ],
      [ "Timer", "docs-async.html#autotoc_md24", null ],
      [ "Deferred callbacks", "docs-async.html#autotoc_md25", null ],
      [ "Threading and lifetime rules", "docs-async.html#autotoc_md26", null ]
    ] ],
    [ "Callback library", "docs-callback.html", [
      [ "Callback types", "docs-callback.html#autotoc_md27", null ],
      [ "AbstractCallback", "docs-callback.html#autotoc_md28", null ],
      [ "DirectCallback", "docs-callback.html#autotoc_md29", null ],
      [ "DeferredCallback", "docs-callback.html#autotoc_md30", [
        [ "Argument ownership", "docs-callback.html#autotoc_md31", null ],
        [ "Lifetime", "docs-callback.html#autotoc_md32", null ]
      ] ],
      [ "NullCallback", "docs-callback.html#autotoc_md33", null ],
      [ "CallbackList", "docs-callback.html#autotoc_md34", null ],
      [ "Choosing a callback type", "docs-callback.html#autotoc_md35", null ]
    ] ],
    [ "Database library", "docs-db.html", [
      [ "Dependencies and CMake", "docs-db.html#autotoc_md36", null ],
      [ "Results and result codes", "docs-db.html#autotoc_md37", null ],
      [ "Client", "docs-db.html#autotoc_md38", [
        [ "Constructing and connecting", "docs-db.html#autotoc_md39", null ],
        [ "Session leases", "docs-db.html#autotoc_md40", null ]
      ] ],
      [ "AbstractAdapter", "docs-db.html#autotoc_md41", [
        [ "Error handling", "docs-db.html#autotoc_md42", null ]
      ] ],
      [ "End-to-end example", "docs-db.html#autotoc_md43", null ],
      [ "QueryBuilder", "docs-db.html#autotoc_md44", [
        [ "SELECT", "docs-db.html#autotoc_md45", null ],
        [ "INSERT and UPDATE", "docs-db.html#autotoc_md46", null ],
        [ "DELETE", "docs-db.html#autotoc_md47", null ],
        [ "Joins, ordering, and pagination", "docs-db.html#autotoc_md48", null ],
        [ "Values and placeholders", "docs-db.html#autotoc_md49", null ]
      ] ],
      [ "Page", "docs-db.html#autotoc_md50", null ],
      [ "Migrations", "docs-db.html#autotoc_md51", null ],
      [ "Logging", "docs-db.html#autotoc_md52", null ],
      [ "Threading summary", "docs-db.html#autotoc_md53", null ]
    ] ],
    [ "Parsing library", "docs-parsing.html", [
      [ "Parser", "docs-parsing.html#autotoc_md54", [
        [ "API", "docs-parsing.html#autotoc_md55", null ],
        [ "Example", "docs-parsing.html#autotoc_md56", null ]
      ] ],
      [ "Packer", "docs-parsing.html#autotoc_md57", [
        [ "API", "docs-parsing.html#autotoc_md58", null ],
        [ "Example", "docs-parsing.html#autotoc_md59", null ]
      ] ],
      [ "Framing and strings", "docs-parsing.html#autotoc_md60", null ],
      [ "Relationship to the old <span class=\"tt\">kouta::io</span> package", "docs-parsing.html#autotoc_md61", null ]
    ] ],
    [ "Utils library", "docs-utils.html", [
      [ "EnumSet", "docs-utils.html#autotoc_md62", [
        [ "Enumeration requirements", "docs-utils.html#autotoc_md63", null ]
      ] ],
      [ "Logger integration", "docs-utils.html#autotoc_md64", [
        [ "ILogger", "docs-utils.html#autotoc_md65", null ],
        [ "LoggerAware", "docs-utils.html#autotoc_md66", null ]
      ] ]
    ] ],
    [ "Namespaces", "namespaces.html", [
      [ "Namespace List", "namespaces.html", "namespaces_dup" ],
      [ "Namespace Members", "namespacemembers.html", [
        [ "All", "namespacemembers.html", null ],
        [ "Functions", "namespacemembers_func.html", null ],
        [ "Variables", "namespacemembers_vars.html", null ],
        [ "Enumerations", "namespacemembers_enum.html", null ]
      ] ]
    ] ],
    [ "Concepts", "concepts.html", "concepts" ],
    [ "Classes", "annotated.html", [
      [ "Class List", "annotated.html", "annotated_dup" ],
      [ "Class Index", "classes.html", null ],
      [ "Class Hierarchy", "hierarchy.html", "hierarchy" ],
      [ "Class Members", "functions.html", [
        [ "All", "functions.html", "functions_dup" ],
        [ "Functions", "functions_func.html", "functions_func" ],
        [ "Variables", "functions_vars.html", null ],
        [ "Typedefs", "functions_type.html", null ],
        [ "Related Symbols", "functions_rela.html", null ]
      ] ]
    ] ],
    [ "Files", "files.html", [
      [ "File List", "files.html", "files_dup" ]
    ] ]
  ] ]
];

var NAVTREEINDEX =
[
"abstract-adapter_8hpp.html",
"classkouta_1_1callback_1_1NullCallback.html#aaa27259a8fcffb00f58d9ec1f90738b3",
"classkouta_1_1db_1_1query_1_1ConditionGroup.html#a2927e554908970e1d1f4beec6063225e",
"classkouta_1_1utils_1_1EnumSet.html#a79e86ec03e6aef277cf5c9ac62408a12",
"namespacekouta_1_1utils.html"
];

var SYNCONMSG = 'click to disable panel synchronization';
var SYNCOFFMSG = 'click to enable panel synchronization';
var LISTOFALLMEMBERS = 'List of all members';