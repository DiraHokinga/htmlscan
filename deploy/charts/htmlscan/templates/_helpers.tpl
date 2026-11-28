{{- define "htmlscan.name" -}}
{{- default .Chart.Name .Values.nameOverride | trunc 63 | trimSuffix "-" }}
{{- end }}

{{- define "htmlscan.fullname" -}}
{{- if .Values.fullnameOverride }}
{{- .Values.fullnameOverride | trunc 63 | trimSuffix "-" }}
{{- else }}
{{- printf "%s-%s" .Release.Name (include "htmlscan.name" .) | trunc 63 | trimSuffix "-" }}
{{- end }}
{{- end }}

{{- define "htmlscan.labels" -}}
app.kubernetes.io/name: {{ include "htmlscan.name" . }}
app.kubernetes.io/instance: {{ .Release.Name }}
app.kubernetes.io/version: {{ .Chart.AppVersion | quote }}
{{- end }}

{{- define "htmlscan.selectorLabels" -}}
app.kubernetes.io/name: {{ include "htmlscan.name" . }}
app.kubernetes.io/instance: {{ .Release.Name }}
{{- end }}
