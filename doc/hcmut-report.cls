\NeedsTeXFormat{LaTeX2e}
\ProvidesClass{hcmut-report}

\DeclareOption*{\PassOptionsToClass{\CurrentOption}{article}}
\ProcessOptions\relax
\LoadClass[11pt,a4paper]{article}

\RequirePackage[utf8]{vntex,inputenc}
\RequirePackage{anyfontsize,amsmath,amssymb}
\RequirePackage[T5]{fontenc}
\IfFileExists{mathptmx.sty}{\RequirePackage{mathptmx}}{\renewcommand{\rmdefault}{ptm}}

\RequirePackage{geometry,graphicx,indentfirst,setspace}
\RequirePackage{booktabs}
\RequirePackage[center]{caption}

\RequirePackage{array,longtable,multicol,multirow,tabularx,ltablex}
\keepXColumns
\RequirePackage[table]{xcolor}
\RequirePackage{titlesec}
\RequirePackage{fancyhdr,hyperref}
\RequirePackage{float}
\RequirePackage{enumitem}
\RequirePackage[super,square,sort]{natbib}
\RequirePackage[english]{babel}

% Required theme colors
\definecolor{primarycolor}{HTML}{1F3864}
\definecolor{linkcolor}{HTML}{0563C1}
\definecolor{tableheader}{HTML}{D9E2F3}
\definecolor{guidecolor}{HTML}{7F7F7F}

% Page geometry (measurements in centimeters: cm)
% Word margins: Top = 2cm, Bottom = 2cm, Left = 2cm, Right = 2cm
% Header from Top = 1.25cm  => top - (headheight + headsep) = 2cm - (0.5cm + 0.25cm) = 1.25cm
% Footer from Bottom = 1.25cm => bottom - footskip = 2cm - 0.75cm = 1.25cm
\geometry{
  paper=a4paper,
  top=2cm,
  bottom=2cm,
  left=2cm,
  right=2cm,
  headheight=0.5cm,
  headsep=0.25cm,
  footskip=0.75cm
}

% Paragraph setup matching Word template:
% - Alignment: Left (\raggedright)
% - Indentation: Left 0cm, Right 0cm, Special: (none) (\parindent=0cm)
% - Spacing: Before 2pt, After 5pt (\parskip = 2pt + 5pt = 7pt)
% - Line spacing: Multiple at 1.17 (\setstretch{1.17})
\setstretch{1.17}
\raggedbottom
\AtBeginDocument{\raggedright}
\setlength{\leftskip}{0cm}
\setlength{\rightskip}{0cm}
\setlength{\parindent}{0cm}
\setlength{\parskip}{7pt}
\setlist{leftmargin=*, topsep=2pt, itemsep=5pt, parsep=2pt, partopsep=0pt}
\setlength{\emergencystretch}{1cm}
\renewcommand{\arraystretch}{1.3}

% Section numbering & colors (#1F3864)
\setcounter{secnumdepth}{3}
\setcounter{tocdepth}{3}

\titleformat{\section}
  {\normalfont\fontsize{16pt}{19.2pt}\selectfont\bfseries\color{primarycolor}}{\thesection.}{0.5em}{}
\titleformat{\subsection}
  {\normalfont\fontsize{14pt}{16.8pt}\selectfont\bfseries\color{primarycolor}}{\thesubsection}{0.5em}{}
\titleformat{\subsubsection}
  {\normalfont\fontsize{13pt}{15.6pt}\selectfont\bfseries\color{primarycolor}}{\thesubsubsection}{0.5em}{}

% Counter numbering within sections
\AtBeginDocument{\counterwithin{equation}{section}}
\AtBeginDocument{\counterwithin{table}{section}}
\AtBeginDocument{\counterwithin{figure}{section}}
\AtBeginDocument{\renewcommand*\bibname{References}}

% Hyperref setup (#0563C1 for links)
\hypersetup{
  colorlinks=true,
  linkcolor=black,
  citecolor=linkcolor,
  urlcolor=linkcolor
}

% Header and footer configuration
\renewcommand{\headrulewidth}{0.4pt}
\renewcommand{\footrulewidth}{0pt}

\pagestyle{fancy}
\fancyhf{}
\fancyhead[L]{\small\textcolor{primarycolor}{CO3009 -- Microprocessors -- Microcontrollers}}
\fancyhead[R]{\small\textcolor{primarycolor}{Two-Road Traffic Light System}}
\fancyfoot[C]{\thepage}

% Helper macros for template elements
\newcommand{\guide}[1]{%
  \par\noindent{\color{guidecolor}\itshape [Guide] #1}\par\vspace{2pt}%
}

\newcommand{\linktext}[1]{%
  \textcolor{linkcolor}{\underline{#1}}%
}

\newcommand{\figureplaceholder}[1]{%
  \begin{tabular}{|>{\centering\arraybackslash}p{\dimexpr\textwidth-2\tabcolsep-2\arrayrulewidth\relax}|}
    \hline
    \vspace{1.2cm}
    #1
    \vspace{1.2cm} \\
    \hline
  \end{tabular}%
}

% Custom metadata commands for the cover page
\newcommand{\@upperuniname}{VIETNAM NATIONAL UNIVERSITY -- HO CHI MINH CITY}
\newcommand{\upperuniname}[1]{\renewcommand{\@upperuniname}{#1}}

\newcommand{\@uniname}{HO CHI MINH CITY UNIVERSITY OF TECHNOLOGY}
\newcommand{\uniname}[1]{\renewcommand{\@uniname}{#1}}

\newcommand{\@deptname}{FACULTY OF COMPUTER SCIENCE AND ENGINEERING}
\newcommand{\deptname}[1]{\renewcommand{\@deptname}{#1}}

\newcommand{\@reporttype}{COURSE PROJECT REPORT}
\newcommand{\reporttype}[1]{\renewcommand{\@reporttype}{#1}}

\newcommand{\@coursename}{COURSE: MICROPROCESSORS -- MICROCONTROLLERS (CO3009)}
\newcommand{\coursename}[1]{\renewcommand{\@coursename}{#1}}

\newcommand{\@topictitle}{TWO-ROAD TRAFFIC LIGHT SYSTEM\\ON THE XNUCLEO-F103RB BOARD}
\newcommand{\topictitle}[1]{\renewcommand{\@topictitle}{#1}}

\newcommand{\@instructor}{Dr. Nguyễn Hòa Hưng}
\newcommand{\instructor}[1]{\renewcommand{\@instructor}{#1}}

\newcommand{\@classname}{[L0x]}
\newcommand{\classname}[1]{\renewcommand{\@classname}{#1}}

\newcommand{\@groupname}{[XX]}
\newcommand{\groupname}[1]{\renewcommand{\@groupname}{#1}}

\newcommand{\@reportplace}{Ho Chi Minh City}
\newcommand{\reportplace}[1]{\renewcommand{\@reportplace}{#1}}

\newcommand{\@reporttime}{... / ....}
\newcommand{\reporttime}[1]{\renewcommand{\@reporttime}{#1}}

\newcommand{\@memberrows}{%
  1 & [Full name] & [Student ID] & [Group] & [Main tasks] & [..]\% \\
  \hline
  2 & [Full name] & [Student ID] & [Group] & [Main tasks] & [..]\% \\
  \hline
  3 & [Full name] & [Student ID] & [Group] & [Main tasks] & [..]\% \\
  \hline
}
\newcommand{\memberrows}[1]{\renewcommand{\@memberrows}{#1}}

\newcommand{\@githublink}{\linktext{https://github.com/<account>/<repo-name>}}
\newcommand{\githublink}[1]{\renewcommand{\@githublink}{#1}}

\newcommand{\@submissionbranch}{[e.g. main / v1.0-final]}
\newcommand{\submissionbranch}[1]{\renewcommand{\@submissionbranch}{#1}}

\newcommand{\@commitid}{[First 7 characters of the commit, e.g. a1b2c3d]}
\newcommand{\commitid}[1]{\renewcommand{\@commitid}{#1}}

% Cover page command matching the CO3009 template
\newcommand{\coverpage}{%
  \pagestyle{empty}
  \begin{center}
    {\normalsize \@upperuniname \par}
    {\normalsize\bfseries \@uniname \par}
    {\normalsize \@deptname \par}
    \vspace{6pt}
    {\color{primarycolor}\rule{0.45\textwidth}{0.8pt}\par}
    \vspace{14pt}

    {\LARGE\bfseries\color{primarycolor} \@reporttype \par}
    \vspace{4pt}
    {\normalsize\bfseries \@coursename \par}
    \vspace{14pt}

    {\normalsize\bfseries\color{primarycolor} TOPIC \par}
    \vspace{4pt}
    {\Large\bfseries\color{primarycolor} \@topictitle \par}
    \vspace{14pt}

    \begin{tabular}{@{}p{2.8cm}l@{}}
      \textbf{Instructor:} & \@instructor \\
      \textbf{Class:}      & \@classname \\
      \textbf{Group:}      & \@groupname \\
    \end{tabular}
  \end{center}

  \vspace{12pt}
  \noindent{\normalsize\bfseries\color{primarycolor} GROUP MEMBERS \par}
  \vspace{4pt}
  \noindent
  \begin{tabularx}{\textwidth}{|c|l|c|c|X|c|}
    \hline
    \rowcolor{tableheader}
    \textbf{No.} & \textbf{Full name} & \textbf{Student ID} & \textbf{Group} & \textbf{Responsibilities} & \textbf{Share} \\
    \hline
    \@memberrows
  \end{tabularx}

  \vspace{12pt}
  \noindent{\normalsize\bfseries\color{primarycolor} PROJECT SOURCE CODE \par}
  \vspace{4pt}
  \noindent
  \begin{tabularx}{\textwidth}{|p{5.2cm}|X|}
    \hline
    \cellcolor{tableheader}\textbf{Project GitHub link} & \@githublink \\
    \hline
    \cellcolor{tableheader}\textbf{Submission branch / tag} & \@submissionbranch \\
    \hline
    \cellcolor{tableheader}\textbf{Final commit hash} & \@commitid \\
    \hline
  \end{tabularx}

  \vfill
  \begin{center}
    {\itshape \@reportplace, \@reporttime \par}
  \end{center}

  \clearpage
  \pagestyle{fancy}
}

% Custom Table of Contents matching template
\newcommand{\maketoc}{%
  \noindent{\fontsize{16pt}{19.2pt}\selectfont\bfseries\color{primarycolor} TABLE OF CONTENTS \par}
  \vspace{4pt}
  \guide{Right-click the table of contents $\rightarrow$ Update Field $\rightarrow$ Update entire table to refresh the page numbers once the report is finished. Delete all [Guide] paragraphs (grey text) before exporting the PDF for submission.}
  \vspace{4pt}
  \@starttoc{toc}
  \clearpage
}
