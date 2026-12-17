#pragma once
#include <Arduino.h>

extern const char index_html[] PROGMEM;

const char index_html[] PROGMEM = R"ESPNALEHTML(<!DOCTYPE html>
<html lang="en">

<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>ESP-Nale [dev]</title>
  <style>
:root {
    --color: #ffffff;
    --background: #000000;
    --light-color: #303030;
}

#navigator-screen {
    width: 256px;
    height: 128px;
    image-rendering: pixelated;
    background: #000;
}
* {
  -webkit-box-sizing: border-box;
     -moz-box-sizing: border-box;
          box-sizing: border-box;
    font-family: "DejaVu Sans Mono", "Consolas", "Menlo";
    color: var(--color);
}
html {
    padding: 0;
    margin: 0;
}
body {
    background-color: var(--background);
    font-size: 12px;
    padding: 10px;
    margin: 0;
}
.act-browse, .btn-action,
.icon-action, .act-edit-file {
    cursor: pointer;
    outline: 0;
}
.btn-action {
    border: 1px solid var(--color);
    background-color: transparent;
    padding: 2px 7px;
    text-decoration: none;
    text-align: center;
}
.btn-action:hover:not(:disabled),
.btn-action.active,
.btn-action:hover:not(:disabled) > *,
.btn-action.active > * {
    background-color: var(--color);
    color: var(--background);
}
.btn-action:disabled  {
    filter: brightness(50%);
    cursor: not-allowed;
}
.icon-action {
    border: 0;
    background-color: transparent;
    width: 24px;
    height: 24px;
    padding: 1px;
    margin: 0;
    text-align: center;
    vertical-align: middle;
    display: inline-block;
    position: relative;
    overflow: hidden;
}
svg > g, svg > path {
    fill: var(--color);
}
.icon-action.act-download svg,
.icon-action.act-download svg > path{
    stroke: var(--color);
    fill: transparent;
}
.icon-action:hover {
    background-color: var(--color);
}
.icon-action:hover svg > g,
.icon-action:hover svg > path {
    fill: var(--background);
}
.icon-action.act-download:hover svg,
.icon-action.act-download:hover svg > path{
    stroke: var(--background);
    fill: var(--color);
}
.inp-uploader {
    opacity: 0;
    position: absolute;
    cursor: pointer;
    top: 0;
}
.container {
    max-width: 800px;
    margin: auto;
    border: 1px solid var(--color);
}
.container .header {
    display: flex;
    justify-content: space-between;
    padding: 5px;
    border-bottom: 1px solid var(--color);
    align-items: center;
    align-content: center;
}
.container .header .title {
    margin: -5px;
    padding: 9px 12px 9px 14px;
    border-right: 1px solid var(--color);
    margin-right: -1px;
    cursor: pointer;
}
.container .free-space {
    border-bottom: 1px solid var(--color);
    justify-content: space-between;
    display: flex;
}
.container .free-space .block-space {
    width: 50%;
    border: 0px;
    border-right: 1px solid var(--color);
    padding: 5px;
    text-overflow: ellipsis;
    white-space: nowrap;
}
.container .free-space .block-space:last-child {
    border: 0px;
}
.container .action-content {
    padding: 5px;
    border-bottom: 1px solid var(--color);
    display: flex;
    justify-content: space-between;
    align-items: center;
}
.container .action-content .breadcrumb {
    display: flex;
    align-content: center;
    gap: 5px;
    padding-left: 5px;
}
.container .content .table {
    width: 100%;
    border: 0px;
    border-collapse: collapse;
    table-layout: fixed;
}
.container .content .table .col-name {
    white-space: nowrap;
    overflow: hidden;
    text-overflow: ellipsis;
}
.container .content .table .col-size {
    width: 90px;
    text-align: right;
}
.container .content .table .col-action {
    width: 130px;
    text-align: right;
}
.container .content .table tbody tr td {
    padding: 5px;
    height: 34px;
}
.container .content .table tbody tr:hover {
    background-color: var(--light-color);
}
.container .content .table thead tr th {
    border-bottom: 1px solid var(--color);
    font-weight: bold;
    font-size: 14px;
    padding: 5px;
}
.table .col-action.type-folder .act-download,
.table .col-action .act-play {
    display: none;
}
.table .col-action.executable .act-play {
    display: inherit;
}
.dialog-background {
    position: fixed;
    top: 0;
    left: 0;
    width: 100%;
    height: 100%;
    background-color: rgba(0,0,0,.8);
    display: flex;
    justify-content: center;
    align-items: center;
    padding:  10px;
}
.dialog {
    border: 1px solid var(--color);
    min-width: 250px;
    max-width: 400px;
    background-color: var(--background);
}
.dialog .dialog-head {
    border-bottom: 1px solid var(--color);
    padding: 5px 10px;
    font-size: 14px;
    font-weight: bold;
    align-items: center;
    display: flex;
    gap: 5px;
}
.dialog .dialog-head span {
    display: inline-block;
}
.dialog .dialog-body {
    padding: 10px;
}
.dialog .dialog-body p:first-child {
    margin-top: 0;
}
.dialog .dialog-body input {
    display: block;
    min-width: 300px;
    width: 100%;
    border: 1px solid var(--color);
    background-color: var(--background);
    outline: 0px;
    padding: 2px 4px;
}
.dialog .dialog-footer {
    padding: 10px;
    border-top: 1px solid var(--color);
    text-align: right;
}
.dialog.navigator {
    max-width: 500px;
}
.dialog.navigator .dialog-head {
    display: flex;
    justify-content: space-between;
    padding-right: 5px;
}
.dialog.navigator .dialog-head select {
    background-color: var(--background);
    padding: 1px;
    border: 1px solid var(--color);
}
.dialog.navigator .dialog-body {
    display: flex;
    flex-wrap: wrap;
    justify-content: center;
    align-items: center;
    gap:  10px;
}
.dialog.navigator #navigator-screen {
    border: 1px solid var(--color);
    border-radius: 3px;
}
.dialog.navigator .navigator-canvas {
    position: relative;
    display: flex;
    flex-direction: column;
    gap: 1px;
    border: 1px solid var(--color);
    border-radius: 3px;
    /* background-color: var(--color); */
}
.dialog.navigator .navigator-canvas > div {
    display: flex;
    flex-direction: row;
    justify-content: center;
    gap: 1px;
}
.dialog.navigator .navigator-canvas .nav {
    width: 38px;
    height: 38px;
    border-radius: 3px;
    padding: 0;
    display: flex;
    align-items: center;
    justify-content: center;
    cursor: pointer;
    background: var(--background);
}
.dialog.navigator .navigator-canvas .nav.nav-ok:before {
    content: "";
    width: 16px;
    height: 16px;
    display: inline-block;
    background-color: var(--color);
    border-radius: 100%;
}
.dialog.navigator .navigator-canvas .nav.nav-page-up svg {
    transform: rotate(-90deg);
}
.dialog.navigator .navigator-canvas .nav.nav-page-down svg {
    transform: rotate(90deg);
}
.dialog.navigator .navigator-canvas .nav.nav-down svg {
    transform: rotate(180deg);
}
.dialog.navigator .navigator-canvas .nav.nav-left svg {
    transform: rotate(-90deg);
}
.dialog.navigator .navigator-canvas .nav.nav-right svg {
    transform: rotate(90deg);
}
@media (hover: hover) and (pointer: fine) {
    .dialog.navigator .navigator-canvas .nav:hover {
        color: var(--background);
        background: var(--color);
    }
    .dialog.navigator .navigator-canvas .nav:hover svg path,
    .dialog.navigator .navigator-canvas .nav:hover svg line {
        color: var(--background);
        fill: var(--background);
    }
    .dialog.navigator .navigator-canvas .nav:hover svg circle {
        stroke: var(--background);
    }
    .dialog.navigator .navigator-canvas .nav.nav-ok:hover:before {
        background-color: var(--background);
    }
}
.dialog.status .dialog-body {
    padding: 10px 0;
    text-align: center;
}
.dialog.setting .dialog-body {
    display: flex;
    flex-direction: column;
    gap: 5px;
}
.dialog.setting .dialog-body .btn-action {
    display: block;
    padding: 6px 5px;
}
.dialog.editor {
    width: 100%;
    max-width: 100%;
    height: 100%;
}
.dialog.editor .dialog-body {
    width: 100%;
    background-color: var(--background);
    border: 0;
    height: calc(100% - 70px);
    padding: 5px;
    outline: 0;
}
.dialog.upload .dialog-body {
    padding: 10px;
}
.dialog.upload .upload-loading {
    width: 350px;
    border: 1px solid var(--color);
    margin-bottom: 5px;
    position: relative;
    padding: 3px 7px;
}
.dialog.upload .dialog-body .upload-loading:last-child {
    margin-bottom: 0;
}
.dialog.upload .upload-loading .bar {
    width: 0;
    background-color: var(--light-color);
    position: absolute;
    top: 0;
    bottom: 0;
    left: 0;
    z-index: 1;
}
.dialog.upload .upload-loading .upload-name {
    z-index: 2;
    position: relative;
    font-weight: bold;
}
.hidden {
    display: none !important;
}
.upload-area, .loading-area {
    position: fixed;
    top: 0;
    left: 0;
    background-color: rgba(0,0,0,.8);
    width: 100%;
    height: 100%;
    display: flex;
    justify-content: center;
    align-items: center;
}
.upload-area::before {
    content: "Drop files here to upload them to current folder";
    border: 3px dashed var(--color);
    background-color: var(--background);
    font-size: 24px;
    padding: 20px;
    height: 300px;
    width: 300px;
    text-align: center;
    font-weight: bold;
    vertical-align: center;
    display: flex;
    align-items: center;
}
.loading-area .text {
    color: var(--color);
    border: 1px solid var(--color);
    padding: 10px 20px;
    min-width: 250px;
    text-align: center;
    max-width: 350px;
    background-color: var(--background);
}
.oinput-file-name {
    white-space: nowrap;
    overflow: hidden;
    text-overflow: ellipsis;
    max-width: 250px;
}
.dialog.navigator .dialog-head div {
    display: flex;
    gap: 5px;
}
#force-reload {
    padding: 0;
    height: 21px;
    display: flex;
    width: 21px;
    justify-content: center;
    align-items: center;
    border:  0;
}
#force-reload svg path{
    fill: var(--background);
}
#force-reload:hover svg path{
    fill: var(--color);
    stroke: var(--background);
}
#force-reload.reloading svg path {
  animation: rotation 1s linear infinite;
  transform-origin: 50% 50%;
}
@keyframes rotation {
  100% {
    transform: rotate(360deg);
  }
}

/* Five-button Navigator pad */
.dialog.navigator .navigator-canvas { gap: 2px; padding: 3px; }
.dialog.navigator .navigator-canvas > div { gap: 2px; }
.dialog.navigator .navigator-canvas .nav { border: 1px solid var(--color); user-select: none; touch-action: none; }
.dialog.navigator .navigator-canvas .nav.nav-ok:before { display: none; }
.dialog.navigator .navigator-canvas .nav.nav-ok { color: var(--color); font-weight: bold; font-size: 11px; }
.dialog.navigator .navigator-canvas .nav.nav-exit { color: var(--color); font-weight: bold; font-size: 9px; }
.dialog.navigator .navigator-canvas .nav-spacer { width: 38px; height: 38px; }
.dialog.navigator .navigator-canvas .nav { -webkit-tap-highlight-color: transparent; }
.dialog.navigator .navigator-canvas .nav:active { background: var(--color); color: var(--background); }
.dialog.navigator .navigator-canvas .nav:active svg path { fill: var(--background); }

  </style>
</head>

<body>

  <div id="login-screen" style="position:fixed;inset:0;z-index:99999;background:#000;color:#fff;display:flex;align-items:center;justify-content:center;padding:20px;font-family:inherit">
    <form id="login-form" style="width:100%;max-width:360px;border:1px solid #444;padding:28px;background:#090909">
      <div style="font-size:22px;font-weight:700;margin-bottom:8px">ESP-NALE</div>
      <label style="display:block;font-size:12px;margin:12px 0 6px">USER</label>
      <input id="login-user" autocomplete="username" required style="width:100%;box-sizing:border-box;background:#111;color:#fff;border:1px solid #555;padding:12px">
      <label style="display:block;font-size:12px;margin:14px 0 6px">PASS</label>
      <input id="login-pass" type="password" autocomplete="current-password" required style="width:100%;box-sizing:border-box;background:#111;color:#fff;border:1px solid #555;padding:12px">
      <button type="submit" style="width:100%;margin-top:20px;background:#fff;color:#000;border:0;padding:12px;font-weight:700;cursor:pointer">Log In</button>
      <div id="login-error" style="color:#ff6666;font-size:12px;margin-top:14px;min-height:16px"></div>
    </form>
  </div>
  <div class="container">
    <div class="header">
      <div class="left-part">
        <span class="title" onclick="Dialog.show('info')">ESP-Nale [<span class="bruce-version">dev</span>]</span>
        <button class="btn-action act-oinput" data-action="serial" disabled title="Not supported by ESP-NALE API">Serial Cmd</button>
        <button class="btn-action act-navigation" onclick="openNavigator()">Navigator</button>
      </div>
      <div class="right-part">
        <button class="btn-action" onclick="Dialog.show('setting')">Setting</button>
        <button class="btn-action" onclick="webuiLogout()">Logout</button>
      </div>
    </div>
    <div class="free-space">
      <span class="btn-action act-browse block-space free-sd" data-path="/" data-drive="SD">
        SDCard [<span>0 MB</span>]
      </span>
      <span class="btn-action act-browse block-space free-fs" data-path="/" data-drive="LittleFS">
        LittleFS [<span>0 MB</span>]
      </span>
    </div>
    <div class="action-content">
      <span class="breadcrumb">
        <svg xmlns="http://www.w3.org/2000/svg" x="0px" y="0px" width="13" height="13" viewBox="0,0,256,256">
          <g fill="currentColor" fill-rule="nonzero" stroke="none" stroke-width="1" stroke-linecap="butt"
            stroke-linejoin="miter" stroke-miterlimit="10" stroke-dasharray="" stroke-dashoffset="0" font-family="none"
            font-weight="none" font-size="none" text-anchor="none" style="mix-blend-mode: normal">
            <g transform="scale(5.12,5.12)">
              <path
                d="M5,4c-1.654,0 -3,1.346 -3,3v6h1h44h1v-2c0,-1.654 -1.346,-3 -3,-3l-26.95508,0.00586c-0.279,-0.101 -0.85602,-1.01967 -1.16602,-1.51367c-0.767,-1.224 -1.56191,-2.49219 -2.87891,-2.49219zM3,15c-0.552,0 -1,0.448 -1,1v27c0,1.657 1.343,3 3,3h40c1.657,0 3,-1.343 3,-3v-27c0,-0.552 -0.448,-1 -1,-1z">
              </path>
            </g>
          </g>
        </svg>
        <span class="current-path">LittleFS://</span>
      </span>
      <div class="body-actions">
        <button class="icon-action" title="Upload files to current folder">
          <input type='file' class="inp-uploader" multiple>
          <svg xmlns="http://www.w3.org/2000/svg" width="21" height="21" viewBox="0 0 24 24">
            <path fill="currentColor" fill-rule="evenodd"
              d="M4.25 5A2.75 2.75 0 0 1 7 2.25h7.987a1.75 1.75 0 0 1 1.421.73l3.014 4.197c.213.298.328.655.328 1.02V19A2.75 2.75 0 0 1 17 21.75H7A2.75 2.75 0 0 1 4.25 19V5ZM7 3.75c-.69 0-1.25.56-1.25 1.25v14c0 .69.56 1.25 1.25 1.25h10c.69 0 1.25-.56 1.25-1.25V8.897H15a.75.75 0 0 1-.75-.75V3.75H7Z"
              clip-rule="evenodd" />
            <path fill="currentColor"
              d="M15.086 13.219a.75.75 0 0 1-1.055.117l-1.28-1.026v3.44a.75.75 0 0 1-1.5 0v-3.44l-1.282 1.026a.75.75 0 0 1-.937-1.172l2.497-1.998a.747.747 0 0 1 .465-.166h.008c.18 0 .344.064.473.17l2.494 1.994a.75.75 0 0 1 .117 1.055Z" />
          </svg>
        </button>
        <button class="icon-action" title="Upload folder to current folder">
          <input type='file' class="inp-uploader" webkitdirectory directory multiple>
          <svg xmlns="http://www.w3.org/2000/svg" width="21" height="21" viewBox="0 0 24 24">
            <path fill="currentColor"
              d="M12.71 10.79a1 1 0 0 0-.33-.21a1 1 0 0 0-.76 0a1 1 0 0 0-.33.21l-2 2a1 1 0 0 0 1.42 1.42l.29-.3v2.59a1 1 0 0 0 2 0v-2.59l.29.3a1 1 0 0 0 1.42 0a1 1 0 0 0 0-1.42ZM19 5.5h-6.28l-.32-1a3 3 0 0 0-2.84-2H5a3 3 0 0 0-3 3v13a3 3 0 0 0 3 3h14a3 3 0 0 0 3-3v-10a3 3 0 0 0-3-3Zm1 13a1 1 0 0 1-1 1H5a1 1 0 0 1-1-1v-13a1 1 0 0 1 1-1h4.56a1 1 0 0 1 .95.68l.54 1.64a1 1 0 0 0 .95.68h7a1 1 0 0 1 1 1Z" />
          </svg>
        </button>
        <button class="icon-action act-oinput" data-action="createFile" title="Create new file">
          <svg width="20" height="20" viewBox="0 0 24 24" xmlns="http://www.w3.org/2000/svg">
            <g id="SVGRepo_iconCarrier" fill="currentColor" fill-rule="nonzero" stroke="none" stroke-width="1">
              <path
                d="M4,23H20a1,1,0,0,0,1-1V6a1,1,0,0,0-.293-.707l-4-4A1,1,0,0,0,16,1H4A1,1,0,0,0,3,2V22A1,1,0,0,0,4,23ZM5,3H15.586L19,6.414V21H5Zm11,9a1,1,0,0,1-1,1H13v2a1,1,0,0,1-2,0V13H9a1,1,0,0,1,0-2h2V9a1,1,0,0,1,2,0v2h2A1,1,0,0,1,16,12Z">
              </path>
            </g>
          </svg>
        </button>
        <button class="icon-action act-oinput" data-action="createFolder" title="Create new folder">
          <svg height="20" width="20" version="1.1" id="Layer_1" xmlns="http://www.w3.org/2000/svg"
            xmlns:xlink="http://www.w3.org/1999/xlink" viewBox="0 0 24 24" xml:space="preserve">
            <g fill="currentColor" stroke-width="1" id="SVGRepo_iconCarrier">
              <polygon points="13,12 13,10 11,10 11,12 9,12 9,14 11,14 11,16 13,16 13,14 15,14 15,12 "></polygon>
              <path d="M21,6V5H11V4h-1V3H3v1H2v16h1v1h18v-1h1V6H21z M20,18h-1v1H5v-1H4V6h1V5h3v1h1v1h10v1h1V18z"></path>
            </g>
          </svg>
        </button>
      </div>
    </div>
    <div class="content">
      <table class="table explorer">
        <thead>
          <tr>
            <th class="col-name">Name</th>
            <th class="col-size">Size</th>
            <th class="col-action">Action</th>
          </tr>
        </thead>
        <tbody>

        </tbody>
      </table>
    </div>
  </div>
  <template id="t">
    <table>
      <tr class="path-row">
        <td colspan="3">..</td>
      </tr>
      <tr class="file-row">
        <td class="col-name"></td>
        <td class="col-size"></td>
        <td class="col-action">
          <button class="icon-action act-play" title="Run disabled" disabled>
            <svg version="1.1" id="Layer_1" xmlns="http://www.w3.org/2000/svg"
              xmlns:xlink="http://www.w3.org/1999/xlink" viewBox="0 0 153.6 153.6" width="20" height="20"
              style="enable-background:new 0 0 153.6 153.6;" xml:space="preserve">
              <path
                d="M48.3,126.3V49.1c0-4.7,5.4-7.4,9.1-4.5l49.3,37.4c2.9,2.2,3,6.6,0.1,9l-49.3,39.8C53.8,133.7,48.3,131.1,48.3,126.3z"
                fill="currentColor"></path>
            </svg>
          </button>
          <a class="icon-action act-download" title="Download">
            <svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"
              stroke-linecap="round" stroke-linejoin="round">
              <path d="M21 15v4a2 2 0 0 1-2 2H5a2 2 0 0 1-2-2v-4"></path>
              <polyline points="7 10 12 15 17 10"></polyline>
              <line x1="12" y1="15" x2="12" y2="3"></line>
            </svg>
          </a>
          <button class="icon-action act-oinput act-rename" data-action="" title="Rename">
            <svg version="1.0" xmlns="http://www.w3.org/2000/svg" width="20" height="20"
              viewBox="0 0 48.000000 48.000000" preserveAspectRatio="xMidYMid meet">
              <g transform="translate(0.000000,48.000000) scale(0.100000,-0.100000)" fill="currentColor" stroke="none">
                <path
                  d="M240 421 c0 -5 9 -13 20 -16 19 -6 20 -15 20 -141 l0 -134 -93 0 c-59 0 -97 4 -105 12 -17 17 -16 182 1 196 7 6 44 12 82 14 94 4 89 22 -7 26 -110 4 -118 -6 -118 -138 0 -136 4 -140 140 -140 93 0 100 -1 100 -20 0 -13 -7 -20 -20 -20 -11 0 -20 -4 -20 -9 0 -18 60 -28 94 -15 23 9 20 24 -4 24 -19 0 -20 7 -20 145 l0 145 33 0 c50 0 57 -14 57 -110 0 -89 -8 -110 -42 -110 -10 0 -18 -7 -18 -15 0 -22 46 -19 70 5 17 17 20 33 20 120 0 118 -12 140 -80 140 -42 0 -54 14 -20 25 38 12 20 25 -35 25 -30 0 -55 -4 -55 -9z" />
              </g>
            </svg>
          </button>
          <button class="icon-action act-delete" title="Delete">
            <svg xmlns="http://www.w3.org/2000/svg" x="0px" y="0px" width="20" height="20" viewBox="0,0,256,256">
              <g fill="currentColor" fill-rule="nonzero" stroke="none" stroke-width="1" stroke-linecap="butt"
                stroke-linejoin="miter" stroke-miterlimit="10" stroke-dasharray="" stroke-dashoffset="0"
                font-family="none" font-weight="none" font-size="none" text-anchor="none"
                style="mix-blend-mode: normal">
                <g transform="scale(10.66667,10.66667)">
                  <path d="M10,2l-1,1h-5v2h16v-2h-5l-1,-1zM5,7v15h14v-15zM8,9h2v11h-2zM14,9h2v11h-2z"></path>
                </g>
              </g>
            </svg>
          </button>
        </td>
      </tr>
    </table>
    <div class="upload-loading">
      <span class="upload-name"></span>
      <div class="bar"></div>
    </div>
  </template>
  <div class="dialog-background hidden">
    <div class="dialog upload hidden">
      <div class="dialog-head">Uploading</div>
      <div class="dialog-body"></div>
    </div>
    <div class="dialog setting hidden">
      <div class="dialog-head">Settings</div>
      <div class="dialog-body">
        <button class="btn-action act-reboot">Reboot</button>
        <button onclick="window.location.href='/logout'" class="btn-action">Log Out</button>
      </div>
      <div class="dialog-footer">
        <button class="btn-action act-dialog-close act-escape">Close</button>
      </div>
    </div>
    <div class="dialog navigator hidden">
      <div class="dialog-head">
        <span>Device Navigator</span>
        <div>
          <button id="force-reload" class="btn-action">
            <svg xmlns="http://www.w3.org/2000/svg" width="18" height="18" viewBox="0 0 24 24">
              <path d="M21 12C21 16.9706 16.9706 21 12 21C9.69494 21 7.59227 20.1334 6 18.7083L3 16M3 12C3 7.02944 7.02944 3 12 3C14.3051 3 16.4077 3.86656 18 5.29168L21 8M3 21V16M3 16H8M21 3V8M21 8H16" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"/>
            </svg>
          </button>
          <select id="navigator-auto-reload">
            <option value="500">Live Preview: 500ms</option>
            <option value="0">Reload After Navigate</option>
            <option value="1000">Auto Reload: 1s</option>
            <option value="2000">Auto Reload: 2s</option>
            <option value="5000">Auto Reload: 5s</option>
            <option value="10000">Auto Reload: 10s</option>
          </select>
        </div>
      </div>
      <div class="dialog-body">
        <canvas id="navigator-screen"></canvas>
        <div class="navigator-canvas">
          <div class="p-up">
            <div class="nav nav-exit" data-action="exit" title="Выйти">EXIT</div>
            <div class="nav nav-up" data-direction="Up" title="Up">
              <svg viewBox="0 0 52 52" width="18" height="18"><path fill="currentColor" d="M43.7,38H8.3c-1,0-1.7-1.3-0.9-2.2l17.3-21.2c0.6-0.8,1.9-0.8,2.5,0l17.5,21.2C45.4,36.7,44.8,38,43.7,38z"/></svg>
            </div>
            <div class="nav-spacer"></div>
          </div>
          <div class="p-mid">
            <div class="nav nav-left" data-direction="Prev" title="Left">
              <svg viewBox="0 0 52 52" width="18" height="18"><path fill="currentColor" d="M43.7,38H8.3c-1,0-1.7-1.3-0.9-2.2l17.3-21.2c0.6-0.8,1.9-0.8,2.5,0l17.5,21.2C45.4,36.7,44.8,38,43.7,38z"/></svg>
            </div>
            <div class="nav nav-ok" data-direction="Sel" title="OK">OK</div>
            <div class="nav nav-right" data-direction="Next" title="Right">
              <svg viewBox="0 0 52 52" width="18" height="18"><path fill="currentColor" d="M43.7,38H8.3c-1,0-1.7-1.3-0.9-2.2l17.3-21.2c0.6-0.8,1.9-0.8,2.5,0l17.5,21.2C45.4,36.7,44.8,38,43.7,38z"/></svg>
            </div>
          </div>
          <div class="p-bot">
            <div class="nav nav-down" data-direction="Down" title="Down">
              <svg viewBox="0 0 52 52" width="18" height="18"><path fill="currentColor" d="M43.7,38H8.3c-1,0-1.7-1.3-0.9-2.2l17.3-21.2c0.6-0.8,1.9-0.8,2.5,0l17.5,21.2C45.4,36.7,44.8,38,43.7,38z"/></svg>
            </div>
          </div>
        </div>
      </div>
      <div class="dialog-footer">
        <button class="btn-action act-dialog-close act-escape">Закрыть</button>
      </div>
    </div>
    <div class="dialog info hidden">
      <div class="dialog-head">Info</div>
      <div class="dialog-body">
        <p>(none)</p>
        <p></p>
        <p>"
            target="_blank">" target="_blank"></a>.
        </p>
      </div>
      <div class="dialog-footer">
        <button class="btn-action act-dialog-close act-escape">Close</button>
      </div>
    </div>
    <div class="dialog oinput hidden">
      <div class="dialog-head">
        <span class="oinput-title">Rename</span>
        <span class="oinput-file-name"></span>
      </div>
      <div class="dialog-body">
        <label for="oinput-input" class="oinput-label">New name:</label>
        <input type="text" id="oinput-input">
      </div>
      <div class="dialog-footer">
        <button class="btn-action act-save-oinput-file">Save</button>
        <button class="btn-action act-dialog-close act-escape">Close</button>
      </div>
    </div>
    <div class="dialog editor hidden">
      <div class="dialog-head">
        Edit: <span class="editor-file-name"></span>
      </div>
      <textarea class="dialog-body file-content" style="resize: none;"></textarea>
      <div class="dialog-footer">
        <button class="btn-action act-save-edit-file" title="CTRL + S">Save</button>
        <button class="btn-action act-run-edit-file" title="ALT + ENTER">Run</button>
        <button class="btn-action act-dialog-close act-escape">Close</button>
      </div>
    </div>
  </div>
  <div class="loading-area hidden">
    <div class="text"></div>
  </div>
  <div class="upload-area hidden"></div>
  <script>
function $(s) { return document.querySelector(s) }
const IS_DEV = false; // ESP-NALE uses same-origin /api routes
const T = {
  master: $('#t'),
  fileRow: function () {
    const tmp = document.createElement('template');
    tmp.innerHTML = this.master.content.querySelector('table tr.file-row').outerHTML;
    return tmp.content;
  },
  pathRow: function () {
    const tmp = document.createElement('template');
    tmp.innerHTML = this.master.content.querySelector('table tr.path-row').outerHTML;
    return tmp.content;
  },
  uploadLoading: function () {
    const tmp = document.createElement('template');
    tmp.innerHTML = this.master.content.querySelector('.upload-loading').outerHTML;
    return tmp.content;
  }
};

const EXECUTABLE = {
  ir: "ir tx_from_file",
  sub: "subghz tx_from_file",
  js: "js run_from_file",
  bjs: "js run_from_file",
  txt: "badusb run_from_file",
  mp3: "play",
  wav: "play"
};

const Dialog = {
  _bg: function (show) {
    let bg = $(".dialog-background");
    let dialogs = document.querySelectorAll(".dialog");
    dialogs.forEach((dialog) => {
      if (!dialog.classList.contains("hidden"))
        dialog.classList.add("hidden");
    });
    if (show) {
      bg.classList.remove("hidden");
    } else {
      bg.classList.add("hidden");
    }
  },
  show: function (dialogName) {
    this._bg(true);
    let dialog = $(".dialog." + dialogName);
    dialog.classList.remove("hidden");
  },
  hide: function () {
    this._bg(false);
    this.loading.hide();
  },
  loading: {
    show: function (message) {
      $(".loading-area").classList.remove("hidden");
      $(".loading-area .text").textContent = message || "Loading...";
    },
    hide: function () {
      $(".loading-area").classList.add("hidden");
    }
  },
  showOneInput: function (name) {
    const dbForm = {
      renameFolder: {
        title: "Rename Folder",
        label: `New Name:`,
        action: "Rename"
      },
      renameFile: {
        title: "Rename File",
        label: `New Name:`,
        action: "Rename"
      },
      createFolder: {
        title: "Create Folder",
        label: `Folder Name:`,
        action: "Create Folder"
      },
      createFile: {
        title: "Create File",
        label: `File Name:`,
        action: "Create File"
      },
      serial: {
        title: "Serial Command",
        label: `Command:`,
        action: "Run"
      }
    };

    let config = dbForm[name];
    if (!config) {
      alert("Invalid dialog name: " + name);
      console.error("Dialog.showOneInput: Invalid dialog name", name);
      return;
    }

    let dialog = $(".dialog.oinput");
    dialog.querySelector(".oinput-title").textContent = config.title;
    dialog.querySelector(".oinput-label").textContent = config.label;
    dialog.querySelector(".oinput-file-name").textContent = "";
    dialog.querySelector(".act-save-oinput-file").textContent = config.action;
    this.show('oinput');
    dialog.querySelector("#oinput-input").value = "";
    dialog.querySelector("#oinput-input").focus();
    return dialog;
  }
};


let webuiAuthenticated = false;
function showLogin(message = "") {
  const panel = document.getElementById("login-screen");
  if (panel) panel.style.display = "flex";
  const error = document.getElementById("login-error");
  if (error) error.textContent = message;
}
function hideLogin() {
  const panel = document.getElementById("login-screen");
  if (panel) panel.style.display = "none";
}
async function checkLogin() {
  try {
    const r = await fetch("/api/session", {cache:"no-store", credentials:"same-origin"});
    webuiAuthenticated = r.ok;
  } catch (_) { webuiAuthenticated = false; }
  if (webuiAuthenticated) {
    hideLogin();
    await fetchSystemInfo();
    await fetchFiles("LittleFS", "/");
  } else {
    showLogin();
  }
}
document.addEventListener("DOMContentLoaded", () => {
  const form = document.getElementById("login-form");
  if (!form) return;

  form.addEventListener("submit", async (event) => {
    event.preventDefault();

    const username = document.getElementById("login-user").value;
    const password = document.getElementById("login-pass").value;
    const button = form.querySelector("button");

    button.disabled = true;
    showLogin("Проверка данных...");

    try {
      // Сначала отдельно проверяем именно логин и пароль.
      const response = await fetch("/api/login", {
        method: "POST",
        headers: {
          "Content-Type": "application/x-www-form-urlencoded;charset=UTF-8"
        },
        body: new URLSearchParams({ username, password }),
        credentials: "same-origin",
        cache: "no-store"
      });

      if (!response.ok) {
        const details = await response.text().catch(() => "");
        if (response.status === 401) {
          showLogin("Неверный логин или пароль");
        } else {
          showLogin("Ошибка входа: HTTP " + response.status + (details ? " — " + details : ""));
        }
        return;
      }

      // Проверяем, что браузер сохранил Set-Cookie и сервер видит сессию.
      const sessionResponse = await fetch("/api/session", {
        method: "GET",
        credentials: "same-origin",
        cache: "no-store"
      });

      if (!sessionResponse.ok) {
        const details = await sessionResponse.text().catch(() => "");
        showLogin("Пароль принят, но сессия не установилась" + (details ? ": " + details : ""));
        return;
      }

      webuiAuthenticated = true;
      document.getElementById("login-pass").value = "";
      hideLogin();

      // Ошибки загрузки интерфейса больше не маскируются под неверный пароль.
      try {
        await fetchSystemInfo();
        await fetchFiles("LittleFS", "/");
      } catch (loadError) {
        console.error("WebUI initialization failed after successful login:", loadError);
        alert("Вход выполнен, но не удалось загрузить данные WebUI: " +
          (loadError?.message || String(loadError)));
      }
    } catch (error) {
      console.error("Login request failed:", error);
      showLogin("Не удалось связаться с ESP-NALE: " + (error?.message || String(error)));
    } finally {
      button.disabled = false;
    }
  });

  checkLogin();
});


async function webuiLogout() {
  try { await fetch("/api/logout", {method:"POST", credentials:"same-origin"}); } catch (_) {}
  webuiAuthenticated = false;
  showLogin("Сеанс завершён");
}

function apiFs(fs) {
  return (fs || currentDrive || "LittleFS").toLowerCase() === "sd" ? "sd" : "lfs";
}
function apiPath(path) {
  if (!path) return "/";
  let p = String(path).replace(/\\/g, "/");
  if (!p.startsWith("/")) p = "/" + p;
  return p.replace(/\/+/g, "/");
}
async function apiRequest(url, method = "GET", data = null) {
  const options = { method, headers: {} };
  let target = url;
  if (data && method === "GET") {
    const params = new URLSearchParams(data);
    target += (target.includes("?") ? "&" : "?") + params.toString();
  } else if (data && method === "POST") {
    options.headers["Content-Type"] = "application/x-www-form-urlencoded;charset=UTF-8";
    options.body = new URLSearchParams(data).toString();
  }
  options.credentials = "same-origin";
  const response = await fetch(target, options);
  if (!response.ok) {
    const message = await response.text().catch(() => "");
    throw new Error(message || `HTTP ${response.status}`);
  }
  return response;
}
async function requestGet(url, data) {
  if (url === "/listfiles") {
    const obj = await (await apiRequest("/api/list", "GET", {
      fs: apiFs(data?.fs), path: apiPath(data?.folder)
    })).json();
    const rows = (obj.files || []).map(f => {
      const name = String(f.name || "").split("/").filter(Boolean).pop() || f.name;
      return `${f.isDir ? "Fo" : "Fi"}:${name}:${f.size ?? 0}`;
    });
    if (apiPath(data?.folder) !== "/") rows.unshift("pa:..:0");
    return rows.join("\n");
  }
  if (url === "/systeminfo") return await (await apiRequest("/api/info")).text();
  if (url === "/getscreen") return await (await apiRequest("/api/screen")).text();

  if (url === "/file" || url.startsWith("/file?")) {
    const queryFromUrl = url.includes("?") ? Object.fromEntries(new URLSearchParams(url.substring(url.indexOf("?") + 1))) : {};
    const q = data instanceof URLSearchParams ? Object.fromEntries(data.entries()) :
      (typeof data === "string" ? Object.fromEntries(new URLSearchParams(data)) : { ...queryFromUrl, ...(data || {}) });
    const fs = apiFs(q.fs), name = apiPath(q.name);
    if (q.action === "edit") return await (await apiRequest("/api/read", "GET", {fs, name})).text();
    if (q.action === "download" || q.action === "image")
      return await (await apiRequest("/api/download", "GET", {fs, name})).blob();
    if (q.action === "delete")
      return await (await apiRequest("/api/delete", "POST", {fs, name})).text();
    if (q.action === "create")
      return await (await apiRequest("/api/mkdir", "POST", {fs, name})).text();
    if (q.action === "createfile")
      return await (await apiRequest("/api/write", "POST", {fs, name, body: ""})).text();
  }
  if (url === "/reboot") return await (await apiRequest("/api/reboot", "POST", {})).text();
  if (url === "/cm") throw new Error("Запуск произвольных команд через WebUI не поддерживается.");
  throw new Error(`Неизвестный API-запрос: ${url}`);
}
async function requestPost(url, data) {
  if (url === "/edit") {
    return await (await apiRequest("/api/write", "POST", {
      fs: apiFs(data?.fs), name: apiPath(data?.name), body: data?.content ?? ""
    })).text();
  }
  if (url === "/rename") {
    const oldName = apiPath(data?.filePath);
    const parent = oldName.substring(0, oldName.lastIndexOf("/") + 1);
    return await (await apiRequest("/api/rename", "POST", {
      fs: apiFs(data?.fs), oldName, newName: apiPath(parent + (data?.fileName || ""))
    })).text();
  }
  if (url === "/cm") throw new Error("Запуск произвольных команд через WebUI не поддерживается.");
  throw new Error(`Неизвестный POST-запрос: ${url}`);
}

function stringToId(str) {
  let hash = 0, i, chr;
  if (str.length === 0) return hash.toString();
  for (i = 0; i < str.length; i++) {
    chr   = str.charCodeAt(i);
    hash  = ((hash << 5) - hash) + chr;
    hash |= 0; // Convert to 32bit integer
  }
  return 'id_' + Math.abs(hash);
}

const _queueUpload = [];
let _runningUpload = false;
function appendFileToQueue(files) {
  Dialog.show('upload');
  let d = $(".dialog.upload");
  for (let i = 0; i < files.length; i++) {
    let file = files[i];
    let filename = file.webkitRelativePath || file.name;
    let fileId = stringToId(filename);
    let progressBar = T.uploadLoading();
    progressBar.querySelector(".upload-name").textContent = filename;
    progressBar.querySelector(".upload-loading .bar").setAttribute("id", fileId);

    d.querySelector(".dialog-body").appendChild(progressBar);
  }
}
async function appendDroppedFiles(entry) {
  return new Promise((resolve, reject) => {
    if (entry.isFile) {
      entry.file((file) => {
        let fileWithPath = new File([file], entry.fullPath.substring(1), { type: file.type });
        appendFileToQueue([fileWithPath]);
        _queueUpload.push(fileWithPath);
        resolve();
      });
    } else if (entry.isDirectory) {
      let proms = [];
      let reader = entry.createReader();
      reader.readEntries((entries) => {
        for (let e of entries) proms.push(appendDroppedFiles(e));
      });

      Promise.all(proms).then(resolve);
    }
  })
}
async function uploadFile () {
  if (_queueUpload.length === 0) {
    _runningUpload = false;
    $(".dialog.upload .dialog-body").innerHTML = "";
    fetchSystemInfo();
    fetchFiles(currentDrive, currentPath);
    Dialog.hide();
    return;
  }

  return new Promise((resolve, reject) => {
    _runningUpload = true;
    let file = _queueUpload.shift();
    let fd = new FormData();
    let filename = file.webkitRelativePath || file.name;
    let fileId = stringToId(filename);
    // Send folder/filesystem fields before the file part so WebServer can read them
    // when the streaming upload callback starts.
    fd.append("path", currentPath);
    fd.append("fs", apiFs(currentDrive));
    fd.append("file", file, filename);

    let realUrl = `/api/upload`;
    let req = new XMLHttpRequest();
    req.upload.onprogress = (e) => {
      if (e.lengthComputable) {
        var percent = (e.loaded / e.total) * 100;
        $("#" + fileId).style.width = Math.round(percent) + "%";
      }
    };
    req.onload = () => {
      uploadFile();
      if (req.status >= 200 && req.status < 300) {
        resolve(req.responseText);
      } else {
        reject();
      }
    };
    req.onabort = () => reject();
    req.onerror = () => reject();
    req.open("POST", realUrl + "?fs=" + encodeURIComponent(apiFs(currentDrive)) + "&path=" + encodeURIComponent(currentPath), true);
    req.send(fd);
  });
}

async function runCommand (cmd) {
  Dialog.loading.show('Running command...');
  try {
    await requestPost("/cm", { cmnd: cmd });
  } catch (error) {
    alert("Failed to run command: " + error.message);
  } finally {
    Dialog.loading.hide();
  }
}

function getSerialCommand(fileName) {
  let extension = fileName.split('.');
  if (extension.length > 1) {
    extension = extension[extension.length - 1].toLowerCase();
    return EXECUTABLE[extension]
  }

  return undefined;
}

function calcHash(str) {
  let hash = 5381;
  str = str.replace(/\r\n/g, '\n').replace(/\r/g, '\n');
  for (let i = 0; i < str.length; i++) {
    hash = ((hash << 5) + hash) ^ str.charCodeAt(i); // djb2 xor variant
    hash = hash >>> 0; // force unsigned 32-bit
  }

  return hash.toString(16).padStart(8, '0');
}

function renderFileRow(fileList) {
  $("table.explorer tbody").innerHTML = "";
  fileList.split("\n").sort((a, b) => {
    let [aFirst, ...aRest] = a.split(':');
    let [bFirst, ...bRest] = b.split(':');

    if (aFirst !== bFirst) {
      return bFirst.localeCompare(aFirst);
    }

    let aRestStr = aRest.join(':').toLowerCase();
    let bRestStr = bRest.join(':').toLowerCase();
    return aRestStr.localeCompare(bRestStr);
  }).forEach((line) => {
    let e;
    let [type, name, size] = line.split(":");
    if (size === undefined) return;
    let dPath = ((currentPath.endsWith("/") ? currentPath : currentPath + "/") + name).replace(/\/\//g, "/");
    if (type === "pa") {
      if (dPath === "/") return;
      e = T.pathRow();
      let preFolder = currentPath.substring(0, currentPath.lastIndexOf('/'));
      if (preFolder === "") preFolder = "/";
      e.querySelector(".path-row").setAttribute("data-path", preFolder);
      e.querySelector(".path-row td").classList.add("act-browse");
    } else if (type === "Fi") {
      e = T.fileRow();
      e.querySelector('.file-row').setAttribute("data-file", dPath);
      e.querySelector('.act-rename').setAttribute("data-action", "renameFile");
      e.querySelector(".col-name").classList.add("act-edit-file");
      e.querySelector(".col-name").textContent = name;
      e.querySelector(".col-name").setAttribute("title", name);
      e.querySelector(".col-size").textContent = size;
      e.querySelector(".col-action").classList.add("type-file");

      let downloadUrl = `/api/download?fs=${apiFs(currentDrive)}&name=${encodeURIComponent(dPath)}`;
      e.querySelector(".act-download").setAttribute("download", name);
      e.querySelector(".act-download").setAttribute("href", downloadUrl);

      let serialCmd = getSerialCommand(name);
      // Arbitrary file execution is not exposed by the ESP-NALE WebUI API.
      e.querySelector(".act-play").disabled = true;
    } else if (type === "Fo") {
      e = T.fileRow();
      e.querySelector(".col-name").classList.add("act-browse");
      e.querySelector('.file-row').setAttribute("data-path", dPath);
      e.querySelector('.act-rename').setAttribute("data-action", "renameFolder");
      e.querySelector(".col-name").textContent = name;
      e.querySelector(".col-name").setAttribute("title", name);
      e.querySelector(".col-action").classList.add("type-folder");
    }
    $("table.explorer tbody").appendChild(e);
  });
}

let currentDrive;
let currentPath;
async function fetchFiles(drive, path) {
  if (String(drive).toLowerCase() === "sd" && sdCardAvailable === false) {
    $(".free-space .free-sd span").textContent = "SD карты нету";
    alert("SD карты нету");
    return;
  }
  currentDrive = drive;
  currentPath = path;
  $(`.act-browse.active`)?.classList.remove("active");
  $(`.act-browse[data-drive='${drive}']`).classList.add("active");
  $(".current-path").textContent = drive + ":/" + path;
  Dialog.loading.show('Fetching files...');
  let req = await requestGet("/listfiles", {
    fs: drive,
    folder: path
  });
  renderFileRow(req);
  Dialog.loading.hide();
}

let sdCardAvailable = null;

async function fetchSystemInfo() {
  Dialog.loading.show('Fetching system info...');
  try {
    let req = await requestGet("/systeminfo");
    let info = JSON.parse(req);
    $(".bruce-version").textContent = info.version || "dev";
    const sd = info.sd || info.SD || {};
    const lfs = info.lfs || info.LittleFS || {};

    const sdPresent = sd.present ?? sd.available ?? sd.mounted ?? sd.ok;
    sdCardAvailable = (typeof sdPresent === "boolean") ? sdPresent : null;

    const sdLabel = $(".free-space .free-sd span");
    if (sdCardAvailable === false) {
      sdLabel.textContent = "SD карты нету";
    } else {
      sdLabel.textContent = `${sd.used ?? "?"} / ${sd.total ?? "?"}`;
    }

    $(".free-space .free-fs span").textContent = `${lfs.used ?? "?"} / ${lfs.total ?? "?"}`;
  } catch (error) {
    console.error("System info error:", error);
    throw error;
  } finally {
    Dialog.loading.hide();
  }
}

async function saveEditorFile(runFile = false) {
  Dialog.loading.show('Saving...');
  let editor = $(".dialog.editor .file-content");
  let filename = $(".dialog.editor .editor-file-name").textContent.trim();
  if (isModified(editor)) {
    $(".act-save-edit-file").disabled = true;
    editor.setAttribute("data-hash", calcHash(editor.value));
    await requestPost("/edit", {
      fs: currentDrive,
      name: filename,
      content: editor.value
    });
  }

  // File execution is not exposed by the ESP-NALE WebUI API.
  Dialog.loading.hide();
}

function isModified(target) {
  let oldHash = target.getAttribute("data-hash");
  let newHash = calcHash(target.value);
  return oldHash !== newHash;
}

async function openNavigator() {
  Dialog.show('navigator');

  const canvas = $("#navigator-screen");
  canvas.width = 128;
  canvas.height = 64;

  await reloadScreen();
  autoReloadScreen();
}

let SCREEN_NAVIGATING = false;
async function runNavigation(direction) {
  if (SCREEN_NAVIGATING) return;
  SCREEN_NAVIGATING = true;
  try {
    const navMap = {
      up: "UP",
      down: "DOWN",
      prev: "LEFT",
      next: "RIGHT",
      sel: "OK"
    };
    const btn = navMap[String(direction).toLowerCase()];
    if (!btn) throw new Error("Неизвестная кнопка: " + direction);
    await apiRequest("/api/press", "GET", { btn });

    // Даем основному loop ESP32 обработать нажатие и перерисовать OLED.
    await new Promise(resolve => setTimeout(resolve, 70));
    // Если фоновое обновление уже идет, дождемся его завершения.
    while (SCREEN_RELOAD) {
      await new Promise(resolve => setTimeout(resolve, 10));
    }
    await reloadScreen();
  } catch (error) {
    alert("Failed to run command: " + error.message);
    console.error(error)
  } finally {
    SCREEN_NAVIGATING = false;
  }
}

async function sendNavigatorExit() {
  try {
    await apiRequest("/api/exit", "GET");

    // Не закрываем окно навигатора: показываем главное меню устройства.
    await new Promise(resolve => setTimeout(resolve, 100));
    while (SCREEN_RELOAD) {
      await new Promise(resolve => setTimeout(resolve, 10));
    }
    await reloadScreen();
  } catch (error) {
    console.error("Exit command failed:", error);
  }
}

const btnForceReload = $("#force-reload");
let SCREEN_RELOAD = false;
async function reloadScreen() {
  if (SCREEN_RELOAD) return;

  SCREEN_RELOAD = true;
  btnForceReload.classList.add("reloading");

  try {
    const response = await apiRequest("/api/screen");
    const bytes = new Uint8Array(await response.arrayBuffer());

    if (bytes.length !== 1024) {
      throw new Error("Неверный размер OLED-буфера: " + bytes.length);
    }

    const canvas = $("#navigator-screen");
    canvas.width = 128;
    canvas.height = 64;

    const ctx = canvas.getContext("2d");
    const image = ctx.createImageData(128, 64);

    for (let y = 0; y < 64; y++) {
      for (let x = 0; x < 128; x++) {
        const byteIndex = (y >> 3) * 128 + x;
        const bit = (bytes[byteIndex] >> (y & 7)) & 1;
        const pixelIndex = (y * 128 + x) * 4;
        const color = bit ? 255 : 0;

        image.data[pixelIndex] = color;
        image.data[pixelIndex + 1] = color;
        image.data[pixelIndex + 2] = color;
        image.data[pixelIndex + 3] = 255;
      }
    }

    ctx.putImageData(image, 0, 0);

  } catch (error) {
    console.error("OLED preview error:", error);
  } finally {
    btnForceReload.classList.remove("reloading");
    SCREEN_RELOAD = false;
  }
}

const eConfigAutoReload = $("#navigator-auto-reload");
let AUTO_RELOAD_SCREEN = null;
async function taskReloader() {
  const timer = parseInt(eConfigAutoReload.value);
  const navigatorOpen = $(".dialog.navigator:not(.hidden)");

  if (timer <= 0 || !navigatorOpen) {
    AUTO_RELOAD_SCREEN = null;
    return;
  }

  await reloadScreen();

  if (parseInt(eConfigAutoReload.value) > 0 &&
      $(".dialog.navigator:not(.hidden)")) {
    AUTO_RELOAD_SCREEN = setTimeout(taskReloader, timer);
  }
}

async function autoReloadScreen() {
  if (AUTO_RELOAD_SCREEN) {
    clearTimeout(AUTO_RELOAD_SCREEN);
    AUTO_RELOAD_SCREEN = null;
  }

  if (parseInt(eConfigAutoReload.value) > 0) {
    taskReloader();
  }
}

/// TFT RENDER
let loadingDrawn = false;
const imageCache = {}; // global
async function renderTFT(data) {
  loadingDrawn = false;
  const canvas = $("#navigator-screen");
  const ctx = canvas.getContext("2d");

  const loadImage = async (url) => {
    if (imageCache[url]) return imageCache[url];
    return new Promise((resolve, reject) => {
      const img = new Image();
      img.onload = () => {
        imageCache[url] = img;
        resolve(img);
      };
      img.onerror = (err) => reject(err);
      img.src = url;
    });
  }

  const drawImageCached = async (img_url, input) => {
    let img = await loadImage(img_url);
    let drawX = input.x;
    let drawY = input.y;

    if (input.center === 1) {
      drawX += (canvas.width-img.width) / 2;
      drawY += (canvas.height-img.height) / 2;
    }
    ctx.drawImage(img, drawX, drawY);
  }

  const color565toCSS = (color565) => {
    const r = ((color565 >> 11) & 0x1F) * 255 / 31;
    const g = ((color565 >> 5) & 0x3F) * 255 / 63;
    const b = (color565 & 0x1F) * 255 / 31;
    return `rgb(${r},${g},${b})`;
  };

  const drawRoundRect = (ctx, input, fill) => {
    const { x, y, w, h, r } = input;
    ctx.beginPath();
    ctx.moveTo(x + r, y);
    ctx.arcTo(x + w, y, x + w, y + h, r);
    ctx.arcTo(x + w, y + h, x, y + h, r);
    ctx.arcTo(x, y + h, x, y, r);
    ctx.arcTo(x, y, x + w, y, r);
    ctx.closePath();
    if (fill) ctx.fill(); else ctx.stroke();
  };

  for (const { fn, in: input } of data) {
    ctx.beginPath();

    switch (fn) {
      case 99: // SCREEN_INFO
        canvas.width=input.width;
        canvas.height=input.height;
      case 0: // FILLSCREEN
        ctx.fillStyle = color565toCSS(input.fg);
        ctx.fillRect(0, 0, canvas.width, canvas.height);
        break;

      case 1: // DRAWRECT
        ctx.strokeStyle = color565toCSS(input.fg);
        ctx.strokeRect(input.x, input.y, input.w, input.h);
        break;

      case 2: // FILLRECT
        ctx.fillStyle = color565toCSS(input.fg);
        ctx.fillRect(input.x, input.y, input.w, input.h);
        break;

      case 3: // DRAWROUNDRECT
        ctx.strokeStyle = color565toCSS(input.fg);
        drawRoundRect(ctx, input, false);
        break;

      case 4: // FILLROUNDRECT
        ctx.fillStyle = color565toCSS(input.fg);
        drawRoundRect(ctx, input, true);
        break;

      case 5: // DRAWCIRCLE
        ctx.strokeStyle = color565toCSS(input.fg);
        ctx.arc(input.x, input.y, input.r, 0, Math.PI * 2);
        ctx.stroke();
        break;

      case 6: // FILLCIRCLE
        ctx.fillStyle = color565toCSS(input.fg);
        ctx.arc(input.x, input.y, input.r, 0, Math.PI * 2);
        ctx.fill();
        break;
      case 7: // DRAWTRIANGLE
        ctx.strokeStyle = color565toCSS(input.fg);
        ctx.beginPath();
        ctx.moveTo(input.x, input.y);
        ctx.lineTo(input.x2, input.y2);
        ctx.lineTo(input.x3, input.y3);
        ctx.closePath();
        ctx.stroke();
        break;

      case 8: // FILLTRIANGLE
        ctx.fillStyle = color565toCSS(input.fg);
        ctx.beginPath();
        ctx.moveTo(input.x, input.y);
        ctx.lineTo(input.x2, input.y2);
        ctx.lineTo(input.x3, input.y3);
        ctx.closePath();
        ctx.fill();
        break;
      case 9: // DRAWELLIPSE
        ctx.strokeStyle = color565toCSS(input.fg);
        ctx.beginPath();
        ctx.ellipse(input.x, input.y, input.rx, input.ry, 0, 0, Math.PI * 2);
        ctx.stroke();
        break;

      case 10: // FILLELLIPSE
        ctx.fillStyle = color565toCSS(input.fg);
        ctx.beginPath();
        ctx.ellipse(input.x, input.y, input.rx, input.ry, 0, 0, Math.PI * 2);
        ctx.fill();
        break;

      case 11: // DRAWLINE
        ctx.strokeStyle = color565toCSS(input.fg);
        ctx.moveTo(input.x, input.y);
        ctx.lineTo(input.x1, input.y1);
        ctx.stroke();
        break;

      case 12: // DRAWARC
        ctx.strokeStyle = color565toCSS(input.fg);
        ctx.lineWidth = (input.r - input.ir) || 1;
        const sa = (input.startAngle + 90 || 0) * Math.PI / 180;
        const ea = (input.endAngle + 90 || 0) * Math.PI / 180;
        const radius = (input.r + input.ir) / 2;
        ctx.beginPath();
        ctx.arc(input.x, input.y, radius, sa, ea);
        ctx.stroke();
        break;

      case 13: // DRAWWIDELINE
        ctx.strokeStyle = color565toCSS(input.fg);
        ctx.lineWidth = input.wd || 1;
        ctx.moveTo(input.x, input.y);
        ctx.lineTo(input.bx, input.by);
        ctx.stroke();
        break;

      case 14: // DRAWCENTRESTRING
      case 15: // DRAWRIGHTSTRING
      case 16: // DRAWSTRING
      case 17: // PRINT
        // This must be enhanced to make font width be multiple of 6px, the font used here is multiple of 4.5px,
        // "\n" are not treated, and long lines do not split into multi lines..
        if(input.bg == input.fg) { input.bg = 0; }
        ctx.fillStyle = color565toCSS(input.bg);

        input.txt = input.txt.replaceAll("\\n", ""); // remove new lines
        var fw = input.size===3 ? 13.5 : input.size===2 ? 9 : 4.5;
        var o = 0;
        if(fn === 15) o = input.txt.length * fw;
        if(fn === 14) o = input.txt.length * fw/2;
        // draw a rectangle at the text area, to avoid overlapping texts
        ctx.fillRect(input.x-o, input.y, input.txt.length * fw, input.size * 8);

        ctx.fillStyle = color565toCSS(input.fg);
        ctx.font = `${input.size * 8}px monospace`;
        ctx.textBaseline = "top";
        ctx.textAlign = fn === 14 ? "center" : fn === 15 ? "right" : "left";
        ctx.fillText(input.txt, input.x, input.y);
      break;

      case 18: // DRAWIMAGE
        let url = `/api/download?fs=${apiFs(input.fs)}&name=${encodeURIComponent(input.file)}`;
        await drawImageCached(url, input);
      break;

      case 19: // DRAWPIXEL
        ctx.fillStyle = color565toCSS(input.fg);
        ctx.fillRect(input.x, input.y, 1, 1);
        break;
      case 20: // DRAWFASTVLINE
        ctx.fillStyle = color565toCSS(input.fg);
        ctx.fillRect(input.x, input.y, 1, input.h);
        break;

      case 21: // DRAWFASTHLINE
        ctx.fillStyle = color565toCSS(input.fg);
        ctx.fillRect(input.x, input.y, input.w, 1);
        break;
    }
  }
}
function drawCanvasLoading() {
  if (loadingDrawn) return;
  loadingDrawn = true;
  const canvas = $("#navigator-screen");
  const ctx = canvas.getContext("2d");
  const width = canvas.width;
  const height = canvas.height;

  // Draw semi-transparent black background
  ctx.save();
  ctx.globalAlpha = 0.8;
  ctx.fillStyle = "#000";
  ctx.fillRect(0, 0, width, height);
  ctx.globalAlpha = 1.0;

  // Draw "Loading" text in the center
  ctx.fillStyle = "#fff";
  ctx.font = "bold 14px 'DejaVu Sans Mono', Consolas, Menlo";
  ctx.textAlign = "center";
  ctx.textBaseline = "middle";
  ctx.fillText("Navigating...", width / 2, height / 2);
  ctx.restore();
}

// По умолчанию включаем живой просмотр, чтобы видеть и физические нажатия.
let oldTimerSession = sessionStorage.getItem("autoReload");
if (!oldTimerSession || oldTimerSession === "0") oldTimerSession = "500";
const savedReloadOption = eConfigAutoReload.querySelector(`option[value="${oldTimerSession}"]`);
(savedReloadOption || eConfigAutoReload.querySelector('option[value="500"]')).selected = true;
eConfigAutoReload.addEventListener("change", async (e) => {
  e.preventDefault();
  autoReloadScreen();
  sessionStorage.setItem("autoReload", eConfigAutoReload.value);
});

btnForceReload.addEventListener("click", async (e) => {
  e.preventDefault();
  drawCanvasLoading();
  await reloadScreen();
});

window.ondragenter = () => $(".upload-area").classList.remove("hidden");
$(".upload-area").ondragleave = () => $(".upload-area").classList.add("hidden");
$(".upload-area").ondragover = (e) => e.preventDefault();
$(".upload-area").ondrop = async (e) => {
  e.preventDefault();
  $(".upload-area").classList.add("hidden")
  const items = e.dataTransfer.items;
  if (!items || items.length === 0) return;

  for (let i of items) {
    let entry = i.webkitGetAsEntry();
    if (!entry) continue;
    await appendDroppedFiles(entry);
  }

  if (!_runningUpload) setTimeout(() => {
    if (_queueUpload.length === 0) return;
    uploadFile();
  }, 100);
};

document.querySelectorAll(".inp-uploader").forEach((el) => {
  el.addEventListener("change", async (e) => {
    let files = e.target.files;
    if (!files || files.length === 0) return;

    appendFileToQueue(files);
    _queueUpload.push(...files);
    if (!_runningUpload) uploadFile();

    this.value = "";
  });
});

$(".container").addEventListener("click", async (e) => {
  let browseAction = e.target.closest(".act-browse");
  if (browseAction) {
    e.preventDefault();
    let drive = browseAction.getAttribute("data-drive")
      || currentDrive
      || "LittleFS";
    let path = browseAction.getAttribute("data-path")
      || browseAction.closest("tr").getAttribute('data-path')
      || "/";
    if (drive === currentDrive && path === currentPath) return;

    fetchFiles(drive, path);
    return;
  }

  let editFileAction = e.target.closest(".act-edit-file");
  if (editFileAction) {
    e.preventDefault();
    let editor = $(".dialog.editor .file-content");
    let file = editFileAction.closest("tr").getAttribute("data-file");
    if (!file) return;
    $(".dialog.editor .editor-file-name").textContent = file;
    editor.value = "";

    // Load file content
    Dialog.loading.show('Fetching content...');
    let r = await requestGet(`/file?fs=${currentDrive}&name=${encodeURIComponent(file)}&action=edit`);
    editor.value = r;
    editor.setAttribute("data-hash", calcHash(r));

    $(".act-save-edit-file").disabled = true;

    $(".act-run-edit-file").classList.add("hidden");

    Dialog.loading.hide();
    Dialog.show('editor');
    return;
  }

  let oActionOInput = e.target.closest(".act-oinput");
  if (oActionOInput) {
    e.preventDefault();
    let action = oActionOInput.getAttribute("data-action");
    if (!action) return;

    let filePath = currentPath;
    let d = Dialog.showOneInput(action);
    if (action.startsWith("rename")) {
      let row = oActionOInput.closest("tr");
      filePath = row.getAttribute("data-file") || row.getAttribute("data-path");
    } else if (action === "serial") {
      filePath = "";
    }

    d.setAttribute("data-cache", `${action}|${filePath}`);
    if (filePath != "") {
      let fName = filePath.substring(filePath.lastIndexOf("/") + 1);
      let fNameSpan = d.querySelector(".oinput-file-name");
      fNameSpan.textContent = ": " + fName;
      fNameSpan.setAttribute("title", fName);
    }

    return;
  }

  let actDeleteFile = e.target.closest(".act-delete");
  if (actDeleteFile) {
    e.preventDefault();

    const row = actDeleteFile.closest(".file-row");
    if (!row) return;

    const file = row.getAttribute("data-file") || row.getAttribute("data-path");
    if (!file) return;

    if (!confirm(`Are you sure you want to DELETE ${file}?\n\nTHIS ACTION CANNOT BE UNDONE!`)) {
      return;
    }

    const driveAfterDelete = currentDrive;
    const pathAfterDelete = currentPath;

    actDeleteFile.disabled = true;
    Dialog.loading.show("Deleting...");

    try {
      await requestGet("/file", {
        fs: driveAfterDelete,
        action: "delete",
        name: file
      });

      // Обновляем данные последовательно: обе функции управляют общим
      // индикатором загрузки, поэтому Promise.all здесь не нужен.
      await fetchSystemInfo();
      await fetchFiles(driveAfterDelete, pathAfterDelete);

    } catch (error) {
      console.error("File deletion failed:", error);
      alert("Не удалось удалить файл:\n" + (error?.message || String(error)));

      // После ошибки пробуем перечитать текущую папку, чтобы интерфейс
      // не оставался со старым или пустым списком.
      try {
        await fetchFiles(driveAfterDelete, pathAfterDelete);
      } catch (refreshError) {
        console.error("File list refresh failed:", refreshError);
      }
    } finally {
      actDeleteFile.disabled = false;
      Dialog.loading.hide();
    }

    return;
  }

  let actPlay = e.target.closest(".act-play");
  if (actPlay) {
    e.preventDefault();
    let cmd = actPlay.getAttribute("data-cmd");
    if (!cmd) return;

    actPlay.blur();
    await runCommand(cmd);
    return;
  }
});


$(".dialog-background").addEventListener("click", async (e) => {
  if (e.target.matches(".act-dialog-close")) {
    e.preventDefault();
    Dialog.hide();
    return;
  }
});

$(".act-save-oinput-file").addEventListener("click", async (e) => {
  let dialog = $(".dialog.oinput");
  let fileInput = $("#oinput-input");
  let fileName = fileInput.value.trim();
  if (!fileName) {
    alert("Filename cannot be empty.");
    return;
  }
  let action = dialog.getAttribute("data-cache");
  if (!action) {
    alert("No action specified.");
    return;
  }

  let refreshList = true;
  let [actionType, path] = action.split("|");
  if (actionType.startsWith("rename")) {
    Dialog.loading.show('Renaming...');
    await requestPost("/rename", {
      fs: currentDrive,
      filePath: path,
      fileName: fileName
    });
  } else if (actionType === "createFolder") {
    Dialog.loading.show('Creating Folder...');
    let urlQuery = new URLSearchParams({
      fs: currentDrive,
      action: "create",
      name: apiPath((path === "/" ? "" : path) + "/" + fileName),
    });
    await requestGet("/file?" + urlQuery.toString());
  } else if (actionType === "createFile") {
    Dialog.loading.show('Creating File...');
    let urlQuery = new URLSearchParams({
      fs: currentDrive,
      action: "createfile",
      name: apiPath((path === "/" ? "" : path) + "/" + fileName),
    });
    await requestGet("/file?" + urlQuery.toString());
  } else if (actionType === "serial") {
    alert("Serial commands are not supported by the ESP-NALE WebUI API.");
    refreshList = false;
  }

  if (refreshList) fetchFiles(currentDrive, currentPath);
  Dialog.hide();
});

$(".act-save-edit-file").addEventListener("click", async (e) => {
  await saveEditorFile();
});

const runEditorBtn = $(".act-run-edit-file");
runEditorBtn.addEventListener("click", async (e) => {
  await saveEditorFile(true);
  runEditorBtn.blur(); // remove focus
});

$(".act-reboot").addEventListener("click", async (e) => {
  e.preventDefault();
  if (!confirm("Are you sure you want to REBOOT the device?")) return;
  Dialog.loading.show('Rebooting...');
  await requestGet("/reboot");
  setTimeout(() => {
    location.reload();
  }, 1000);
});

const navigatorCanvas = $(".navigator-canvas");
let ignoreNavigatorClickUntil = 0;

navigatorCanvas.addEventListener("click", async (e) => {
  let nav = e.target.matches(".nav") ? e.target : e.target.closest(".nav");
  if (!nav) return;
  if (Date.now() < ignoreNavigatorClickUntil) {
    e.preventDefault();
    e.stopPropagation();
    return;
  }
  if (nav.dataset.action === "exit") {
    await sendNavigatorExit();
    return;
  }
  await runNavigation(nav.dataset.direction.toLowerCase());
});

window.addEventListener("keydown", async (e) => {
  let key = e.key.toLowerCase();
  if ($(".dialog.editor:not(.hidden)")) { // means editor tab is open
    if ((e.ctrlKey || e.metaKey) && key === "s") {
      e.preventDefault();
      e.stopImmediatePropagation();

      await saveEditorFile();
    } else if (e.altKey && key === "enter") {
      e.preventDefault();
      e.stopImmediatePropagation();

      await saveEditorFile(true);
    }
  }

  if ($(".dialog.navigator:not(.hidden)")) {
    const map_navigator = {
      "arrowup": "Up",
      "arrowdown": "Down",
      "arrowleft": "Prev",
      "arrowright": "Next",
      "enter": "Sel",

    };

    if (key === 'r') {
      e.preventDefault();
      e.stopImmediatePropagation();
      return;
    }

    if (key in map_navigator) {
      e.preventDefault();
      e.stopImmediatePropagation();
      $(`.navigator-canvas .nav[data-direction="${map_navigator[key]}"]`).click();
      return;
    }
  }

  if (key === "escape" && $(".dialog-background:not(.hidden)")) {
    if ($(".dialog.editor:not(.hidden)")) {
      let editor = $(".dialog.editor .file-content");
      if (isModified(editor)) {
        if (!confirm("You have unsaved changes. Do you want to discard them?")) {
          return;
        }
      }
    }

    let btnEscape = $(".dialog:not(.hidden) .act-escape");
    if (btnEscape) btnEscape.click();
    return;
  }
});

$(".file-content").addEventListener("keyup", function (e) {

  if ($(".dialog.editor:not(.hidden)")) {
    // map special characters to their closing pair
    map_chars = {
      "(": ")",
      "{": "}",
      "[": "]",
      '"': '"',
      "'": "'",
      "`": "`",
      "<": ">"
    };

    // if the key pressed is a special character, insert the closing pair
    if (e.key in map_chars) {
      var cursorPos = this.selectionStart;
      var textBefore = this.value.substring(0, cursorPos);
      var textAfter = this.value.substring(cursorPos);
      this.value = textBefore + map_chars[e.key] + textAfter;
      this.selectionStart = cursorPos;
      this.selectionEnd = cursorPos;
    }

    $(".act-save-edit-file").disabled = !isModified(e.target);
  }
});

// Initial loading is performed only after successful login.

  </script>
</body>
</html>
)ESPNALEHTML";