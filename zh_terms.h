#pragma once
// Locally authored vocabulary. Columns: topic, Chinese term, English expressions.
// A '+' marks a distinctive phrase. A '-' marks an ambiguous word.
namespace Chinese {
static constexpr auto nouns = LR"zh(
0+|项目进度|project progress,project status,progress report,status update,status updates,weekly status
0+|甘特图|gantt,gantt chart,gantt charts
0+|项目排期|project timeline,project schedule,project schedules
0+|可行性分析|feasibility analysis,feasibility study
0+|用户反馈|customer feedback,user feedback,customer complaints,user complaints
0+|需求分析|requirements analysis,requirement analysis,requirement gathering
0+|用户画像|user persona,customer persona
0+|产品策略|product strategy,product vision
0+|实施方案|implementation plan,action plan
0+|任务分配|task assignment,task assignments
0+|头脑风暴|brainstorm,brainstorming,ideation,idea generation
0+|需求澄清|requirements clarification,clarify requirements,clarifying question
0+|项目规划|project planning,project plan
0+|任务拆解|task breakdown,task decomposition,break down tasks
0+|产品需求|product requirements,product requirement,prd
0+|提示词|prompt,prompting,prompt engineering,system prompt
0+|决策分析|decision making,decision support,decision matrix
0+|流程规划|workflow planning,planning workflow
0|项目目标|objective,okr,project goal
0|战略|strategy,strategies,strategic
0|需求|requirement,requirements,feature request,user story
0+|路线图|roadmap,roadmaps,product roadmap,product roadmaps,project roadmap
0|规划|plan,planner,planning
0|方案|proposal,solution,approach
0|目标|goal,goals
0|设计原则|design principle,principles
0|产品|product management,product manager
0|方案取舍|tradeoff,tradeoffs,trade off
0|决策|decision,choice,decisions
0|里程碑|milestone
0|优先级|priority,priorities,prioritization
0|任务清单|checklist,to do list,todo list
0|风险|risk,risks
0|创意|idea,ideas
0|思维导图|mind map,mindmap
0-|问题|question,questions,problem
0-|任务|task,tasks,todo
0-|项目|project,projects
0-|产品|product,products
1+|执行计划|execution plan,query plan,query plans
1+|执行耗时|execution time,execution times,run time
1+|内存占用|memory usage,memory consumption,memory footprint,peak memory,memory allocation
1+|性能分析|performance analysis,performance profiling,performance test,load testing
1+|程序性能|application performance,app performance,runtime speed,code performance,software performance
1+|UML 图|uml,uml diagram,uml diagrams
1+|调用关系|dependency tree,call graph
1+|调试信息|debug output,debug log,debug logs
1+|代码质量|code quality,static analysis
1+|测试报告|test report,test results
1+|代码注释|code comment,code comments,docstring,docstrings
1+|命令行工具|cli tool,cli tools,command line tool
1+|程序包版本|package version,package versions
1+|编译错误|compiler error,compilation error,build failure
1+|硬件时序|timing analysis,timing closure,timing report
1|C 语言|c programming,c language
1|VS Code|vs code,vscode
1|Node.js|node js,nodejs
1|Swift|swift,swift ui,swiftui
1|Android|android
1|网页组件|component,components
1+|代码审查|code review,code reviewer,review code,review changes
1+|合并请求|pull request,pull requests,merge request,merge requests,pr review
1+|单元测试|unit test,unit testing,unit tests,test case,test cases
1+|集成测试|integration test,integration tests,integration testing
1+|端到端测试|end to end test,end to end testing,e2e
1+|回归测试|regression test,regression testing,regression tests
1+|测试覆盖率|test coverage,code coverage
1+|网页应用|web app,web application,webapp
1+|构建日志|build log,build logs,ci log,ci logs
1+|运行日志|application log,pod logs,server logs,system logs,container logs
1+|提交说明|git commit message,commit messages,commit message,git commit messages
1+|网页测试|web testing,browser testing,ui tests
1+|包管理|package management
1+|技术规范|specification,specifications,spec
1+|代码格式|code formatting,code style
1+|问题跟踪|issue tracking,issue tracker,github issues
1+|数据结构|data structures,data structure
1+|应用程序|application,app,applications
1+|前端界面|front end,frontend,front end development
1+|后端服务|back end,backend
1+|持续集成|continuous integration,ci cd,github actions,ci pipeline
1+|发布日志|release notes,change log,changelog
1+|Git 分支|git branch,git branches
1+|提交记录|git commit,git commits,git history,commit history
1+|版本库|source repository,code repository,git repository,git repo
1+|竞态条件|race condition,race conditions
1+|错误日志|error log,error logs,stack trace,crash log
1+|内存泄漏|memory leak,memory leaks
1+|接口文档|api documentation,api docs,openapi specification
1+|接口测试|api test,api testing
1+|性能瓶颈|bottleneck,performance bottleneck,performance bottlenecks
1+|软件依赖|dependency,dependencies,dependency graph
1+|数据库迁移|database migration,schema migration
1+|调试|debugger,debugging,troubleshooting
1|代码|code,coding,source code,source files,snippet,programming
1|代码库|codebase,repository,repositories,repo,repos
1|代码差异|diff,patch,patches
1|分支|branch,branches
1|提交|commit,commits
1|构建|build,builds,compiler,compilation
1|部署|deployment,deployments
1|软件包|package,packages,npm,pypi
1|缺陷|bug,bugs,defect
1|测试|test,testing,tests,test suite
1|程序崩溃|crash,crashes
1|性能|performance,profiling,profiler,benchmark,benchmarks
1|程序|program,programs
1|安全检查|security review,security audit,secure coding
1|接口|api,apis,endpoint,endpoints,rest api,interface
1|数据库|database,databases,db
1+|SQL 查询|sql,sql query,sql queries,sql statement,sql statements
1|数据表|database table,database tables
1|数据库结构|schema
1|函数|function,functions
1|正则表达式|regex,regular expression
1|故障|failure,failures,incident,incidents
1|开发环境|development environment,developer environment,dev environment
1|容器|container,containers
1|脚本|script,scripts,scripting
1|插件|plugin,plugins,extension
1+|软件架构|software architecture,architecture,system architecture,application architecture
1|硬件设计|fpga,rtl,verilog,systemverilog,vhdl,vivado
1|嵌入式开发|embedded,firmware,microcontroller
1|Python|python,pytest
1|JavaScript|javascript,js
1|TypeScript|typescript,tsx
1|React|react,reactjs
1|Vue|vue,vuejs
1|Rust|rust
1|Go|golang
1|Java|java
1|Docker|docker,dockerfile
1|Kubernetes|kubernetes,k8s
1|PostgreSQL|postgresql,postgres,postgre sql
1|SQLite|sqlite,sq lite
1|MySQL|mysql,my sql
1|GitHub|github,git hub
1|Git|git
1|Linux|linux
1|PowerShell|powershell
1-|日志|log,logs,logging
1-|版本|version,release
1-|错误|error,errors,exception
2+|录音|voice recording,voice recordings,audio recording,audio recordings
2+|手写笔记|handwritten notes,handwritten note,handwriting
2+|播客|podcast,podcasts,podcast episode,podcast episodes
2+|每日简报|daily digest,daily briefing,daily summary,news digest,news roundup
2+|周报|weekly report,weekly digest,weekly update
2+|邮件回复|email reply,email response,reply to email
2+|术语表|glossary,terminology
2+|听课笔记|class notes,course notes
2+|文章提纲|article outline,writing outline,content outline
2+|会议议程|meeting agenda
2+|共享文档|google docs,google doc
2+|合同条款|contract clauses,contract terms
2+|法律条文|legal provisions,legal clauses
2+|文献笔记|research notes,paper notes
2+|面试|interview,interviews
2|LaTeX|latex
2|标签|tag,tags
2|章节|chapter,chapters
2+|会议纪要|meeting notes,meeting minutes,meeting summary,meeting transcript,meeting transcripts
2+|学术写作|academic writing,scientific writing
2+|技术文档|technical documentation,technical document,technical documents,technical docs
2+|知识库|knowledge base,knowledge management,knowledge graph
2+|英文写作|english writing,english text
2+|文章摘要|article summary,article summaries
2+|简历|resume,cv,curriculum vitae
2+|求职信|cover letter
2+|邮件草稿|email draft,draft email,draft emails
2+|学习卡片|flashcard,flashcards,study cards,revision cards
2+|课堂讲稿|lecture notes,lecture transcript,lecture transcripts
2+|读书笔记|reading notes,book notes
2+|博客文章|blog post,blog posts
2+|笔记|note taking,notes,obsidian notes
2+|社交媒体文案|social media copy,social media post,social media posts
2+|字幕|subtitle,subtitles,srt
2+|文案|copywriting,copywriter,marketing copy
2+|翻译|translation,translator,translations,localization
2+|技术新闻|technology news,tech news
2+|新闻|news,headlines
2+|会议录音|meeting recording,meeting recordings
2+|语音转写|speech to text,audio transcription,speech recognition
2+|语音合成|text to speech,tts
2+|内部链接|internal links,internal link,wikilinks,backlinks
5+|磁盘空间|disk space,disk usage,free space,storage space,storage usage
5+|预订|reservation,reservations,booking,bookings
5+|日程冲突|calendar conflict,calendar conflicts,scheduling conflict,scheduling conflicts,overlapping events
5+|骑行路线|cycling route,bike route,bicycle route,cycling routes
5+|机票|airfare,airfares,flight prices,flight tickets
5+|列车时刻|train schedule,train schedules,train timetable
5+|路线|route,routes,routing directions
5+|出行|travel,commute,transportation
5+|骑行|bike,bicycle,bicycles,cycling,cyclist,cycling trip
5+|酒店|hotel,hotels,accommodation
5+|航班|flight,flights
5+|购物清单|shopping list,grocery list
5+|购物|shopping,groceries
5+|压缩归档|archive files,file archiving
5+|文件系统|filesystem,file system
5+|缓存|cache,caches
5+|桌面|desktop,desktop environment
5+|网页表单|web form,web forms
5+|共享文件|shared files,file sharing
5|车票|ticket price,ticket prices,train tickets
5|公园|park,parks
5|元数据|metadata,exif
5|下载文件|downloaded files
5+|书签|browser bookmarks,browser bookmark
2+|文件链接|broken links,dead links,broken link,invalid links
2+|引用格式|citation style,citation format
2+|文档模板|document template,document templates
2+|政策条款|policy,policies
2+|合同|contract,contracts
2+|法律文档|legal document,legal documents
2|会议|meeting,meetings
2|待办事项|action item,action items
2|负责人|assignee,assignees,owner,owners
2|截止日期|deadline,deadlines,due date,due dates
2|文档|document,documents,docs,documentation,documenting
2|说明文件|readme
2|文章|article,articles,essay,essays
2|笔记|note,notebook,notebooks
2|小说|fiction,novel,novels
2|写作|writing,writer
2|文本|text,texts,prose
2|文稿|transcript,transcripts,manuscript
2|日记|journal,diary
2|书籍|book,books,ebook,ebooks
2|课程|course,lesson,lecture,lectures,lessons
2|学习资料|study guide,learning material
2|题目|quiz,quizzes,exam,exams
2|博客|blog
2|语法|grammar,spelling,typo,typos
2|故事|story,stories
2|邮件|email,emails,mail,gmail,inbox
2|简报|briefing,newsletter,digest,daily brief
2|Markdown|markdown,md
2|Word 文档|docx,microsoft word,word document,word documents,to word,into word,from word
2|PDF 文档|pdf,pdfs
2|Obsidian|obsidian
2|Notion|notion
2|文字识别|ocr,optical character recognition
2|中文|chinese,mandarin,simplified chinese
2|英文|english
2-|内容|content
2-|摘要|summary,summaries,abstract
2-|链接|link,links,hyperlink
2-|标题|title,headline
3+|人像照片|headshot,headshots,portrait,portraits,portrait photo,profile photos
3+|透明背景|transparent background,transparent png
3+|图像放大|upscale image,image upscaling,super resolution
3+|图片素材|stock photos,stock images,stock assets,adobe stock
3+|社交媒体|instagram,social media,social post
3+|设计样机|mockup,mockups,product mockup
3+|交互原型|interactive prototype,interactive mockup
3+|视频剪辑|video editing,video edit,video clips,rough cut,quick cut
3+|网页设计|webpage design,website layout
3+|图片背景|image background,photo background
3+|矢量插画|vector illustration,vector illustrations
3+|视频封面|video cover,youtube thumbnail,youtube thumbnails
3+|图像对比|image comparison,before and after,side by side comparison
3+|设计模板|design template,design templates,template design
3+|音频降噪|audio cleanup,noise reduction,remove background noise,audio denoising,clean up audio
3+|情绪板|moodboard,moodboards,mood board,mood boards
3+|音效|sound effects,sound effect,sfx
3+|品牌规范|brand guidelines,brand kit,brand kits,brand assets
3+|演示文稿|presentation,presentations,powerpoint,power point,ppt,pptx,slide deck,slide decks,pitch deck,slides,slideshow,slide
3+|文字配音|spoken audio,voice over,voiceover
3+|配色对比度|color contrast,colour contrast
3+|网页界面|web interface,web interfaces,website design
3+|浏览器截图|browser screenshots,browser screenshot
3+|图像压缩|image compression,image compressor
3+|界面组件|ui components,ui component,component library
3+|设计稿|design file,design mockup,figma design
3+|品牌配色|brand color palette,brand colors,brand colours
3+|配色方案|color palette,colour palette,color scheme,palette
3+|视觉设计|visual design,graphic design,visual identity
3+|界面设计|ui design,ux design,ui ux,web design,interface design
3+|设计系统|design system,design tokens,design token
3+|品牌标识|brand identity,branding,logo,logos
3+|产品照片|product photo,product photos,product image
3+|背景移除|background removal,remove background
3+|网页截图|web screenshot,page screenshot
3+|用户界面|user interface,user experience
3+|落地页|landing page,landing pages
3+|信息图|infographic,infographics
3+|缩略图|thumbnail,thumbnails
3+|矢量图|vector graphic,vector graphics,svg
3|设计|design,designer,designs
3|图片|image,images,picture,pictures,photograph,photographs
3|照片|photo,photos,photography
3|音频|audio,music,sound
3|视频|video,videos,clip,clips,footage,youtube
3|动画|animation,animations
3|游戏|game,games
3|色彩|color,colors,colour,colours
3|对比度|contrast,wcag contrast
3|品牌|brand,brands
3|插画|illustration,illustrations
3|画布|canvas
3|界面|ui,ux,wireframe,wireframes,prototype
3|布局|layout,layouts
3|海报|poster,posters,banner
3|字体|font,fonts,typography
3|图标|icon,icons
3|示意图|diagram,diagrams,flowchart,mindmap,mermaid
3|样式|style,styles,css,tailwind
3|三维模型|3d,blender,mesh
3|主题|theme,themes
3|截图|screenshot,screenshots
3|Figma|figma
3|Canva|canva
3|Photoshop|photoshop
3-|背景|background
3-|页面|page,pages
4+|缺失值|missing values,missing data,null values,missing entries
4+|异常值|outlier,outliers,anomaly,anomalies
4+|重复数据|duplicate records,duplicate rows
4+|论文方法|research methods,methodology
4+|研究发现|key findings,main findings,research findings
4+|实验设计|experimental design,design of experiments
4+|假设检验|hypothesis test,hypothesis tests
4+|对照实验|controlled experiment,ab testing,a b tests
4+|市场规模|market size,market sizing
4+|业务指标|business metric,business metrics,key performance indicator,key performance indicators
4+|交互式图表|interactive chart,interactive charts,interactive visualization
4+|图形语法|grammar of graphics
4+|置信区间|confidence intervals,confidence interval
4+|吞吐量|throughput
4+|丢包率|packet loss,packet loss rate
4+|信道容量|channel capacity
4+|误码率|bit error rate,bit error rates,ber
4+|误包率|packet error rate
4+|无线网络|wireless network,wireless networks
4+|卫星通信|satellite communication,satellite communications,satellite link
4+|低轨卫星|leo satellite,leo satellites,low earth orbit
4+|卫星星座|satellite constellation,satellite constellations
4+|频谱|spectrum,spectra,spectral analysis,frequency spectrum
4+|射频信号|radio frequency,rf waveform,rf waveforms,rf signals
4+|信道估计|channel estimation
4+|雷达|radar,radars
4+|波束赋形|beamforming,beam forming
4+|天线阵列|antenna array,antenna arrays
4+|通信链路|communication link,communication links,link budget
4+|时延|latency,network delay
4+|数值计算|numerical computation,numerical analysis
4+|优化算法|optimization algorithm,optimization algorithms
4+|图像处理|image processing,computer vision
4+|波形|waveform,waveforms
4|温度|temperature,temperatures
4|方法|method,methods
4|趋势|trend,trends
4|统计分布|distribution,distributions
4+|文献综述|literature review,systematic review,related work
4+|文献检索|literature search,paper search,academic search
4+|研究论文|research paper,research papers,academic paper,academic papers,scientific paper
4+|参考文献|references,bibliography,citation,citations,bibtex
4+|实验结果|experiment results,experimental results
4+|数据分析|data analysis,data analytics,analytics,exploratory data analysis
4+|数据清洗|data cleaning,data cleansing
4+|数据可视化|data visualization,data visualisation,data visualizations,data visualisations
4+|数据质量|data quality
4+|统计分析|statistical analysis,statistics,statistical
4+|机器学习|machine learning,deep learning,neural network
4+|强化学习|reinforcement learning
4+|时间序列|time series
4+|销售数据|sales data,sales figures
4+|市场调研|market research
4+|数据集|dataset,datasets,data set
4+|电子表格|spreadsheet,spreadsheets,workbook,workbooks,excel spreadsheet,google sheets
4+|财务报表|financial statement,financial statements,financial report
4+|信噪比|signal to noise ratio,signal to noise ratios,snr
4+|卫星轨迹|satellite trajectory,satellite trajectories,satellite orbit,satellite orbits
4+|卫星切换|satellite handover,handover statistics
4+|信号处理|signal processing,wireless communication
4+|星表|stellar catalog,stellar catalogs,star catalog
4+|电池寿命|battery life,remaining useful life
4+|锂电池|lithium ion battery,lithium ion cells
4+|汇率|foreign exchange,exchange rate,exchange rates,forex
4+|货币换算|currency conversion,currency converter
5+|出行时间|travel time,journey time,trip time,commute time
4+|预测模型|predictive model,forecast model
4+|数据管道|data pipeline,data pipelines
4+|调查问卷|survey,surveys,questionnaire
4+|数据表|dataframe,data frame
4+|地图数据|geospatial,geolocation,gis
4+|遥感影像|remote sensing,satellite imagery
4+|审稿意见|peer review,review comments
4+|引文|cite,cited works
4+|数据查询|query,queries
4+|潮汐|tide,tides,coastal tides
5|路程|journey,distance,distances
4+|回归分析|regression,regression analysis
4+|数据透视表|pivot table,pivot tables
4+|坐标|coordinates,coordinate
4+|无线通信|wireless,antenna,antennas
4+|噪声|noise,interference
4+|统计检验|hypothesis testing,statistical test
4|模型参数|parameters,hyperparameters
4|金融数据|investment,financial data,transactions
4|论文|paper,papers,publication,publications,preprint,arxiv
4|文献|literature,reference manager
4|文献库|zotero,mendeley
4|研究|research,scientific,study,studies
4|实验|experiment,experiments,experimental
4|仿真|simulation,simulator,simulations,matlab,simulink
4|图表|chart,charts,graph,graphs,plot,plots
4|仪表板|dashboard,dashboards
4|指标|metric,metrics,kpi,kpis
4|数据|data
4|图像数据|image dataset
4|数据源|data source,data sources
4|曲线|curve,curves
4|观测数据|observation,observations
4|模型|model,models,modeling,modelling,llm
4|训练|training,fine tuning
4|数学公式|math,mathematics,formula,formulas,formulae,equation,equations
4|市场|market,markets,marketing
4|股票|stock,stocks,portfolio
4|价格|price,prices,pricing
4|预算|budget,budgets
4|财务|finance,financial
4|开支|expense,expenses,spending
4|发票|invoice,invoices,receipt,receipts
4|账单|bill,bills,billing
4+|保险条款|insurance policy,insurance policies,insurance
4|销售|sales,revenue
4|卫星|satellite,satellites
4|轨迹|trajectory,trajectories,orbit,orbits
4|地面站|ground station,ground stations
4|信号|signal,signals
4|电池|battery,batteries
4|地图|map,maps,geographic
4|天气|weather,weather forecast,rainfall
4|Excel 表格|excel,xlsx
4|CSV 表格|csv
4|数据笔记本|jupyter,jupyter notebook
4-|分析|analysis,analyzer,analyst
4-|报告|report,reports
4-|表格|table,tables,sheet,sheets
4-|结果|results,result
5+|文件整理|file organization,file organizer,organize files
5+|重复文件|duplicate file,duplicate files,file duplicates
5+|文件名|filename,filenames,file name,file names
5+|文件备份|file backup,back up files,backup files
5+|网页抓取|web scraper,web scraping,web crawl,web crawler
5+|网页搜索|web search,internet search
5+|浏览器自动化|browser automation,automate browser
5+|任务调度|task scheduler,scheduled task,scheduled tasks
5+|日历事件|calendar events,calendar event,google calendar
5+|工作流程|workflow,workflows
5+|命令行|command line,terminal,cli,shell
5+|技能|skill,skills,agent skill,agent skills
5+|自动化|automation,automations
5+|收件箱|inbox management,email management
5+|系统设置|system settings,system configuration
5+|下载目录|downloads folder,download folder
5+|自动提醒|notifications,notification service
5+|收件箱|email inbox,mailbox
5+|日常工作|routine,daily tasks,recurring tasks
5+|批量处理|batch processing
5+|邮件提醒|email alerts,email notifications
5+|聊天记录|chat history,chat log,conversation,conversations
5+|行程|itinerary,travel plan,trip
5+|餐食|meal,meals,recipe,recipes
5+|日常习惯|habit,habits
5+|文件夹|directory tree,file tree
5|文件|file,files
5|目录|folder,folders,directory,directories
5|压缩包|archive,archives,zip
5|浏览器|browser,browsers,chrome,edge
5|网站|website,websites,site,sites
5|网页|web page,web pages,webpage,webpages,web,html
5|书签|bookmark,bookmarks
5|云盘|drive,google drive,onedrive,dropbox
5|备份|backup,backups
5|剪贴板|clipboard
5|日历|calendar
5|日程|schedule,scheduling,agenda
5|提醒|reminder,reminders
5|通知|notification,notifications,alert,alerts
5|消息|message,messages,chat,chats,slack,discord
5|通讯录|contact,contacts
5-|下载|download,downloads
5|配置|config,configuration,settings
5|服务器|server,servers
5|网络|network,networks
5|设备|device,devices
5|快捷键|shortcut,shortcuts,hotkey
5|邮件附件|attachment,attachments
5|日期|date,dates
5|时区|time zone,time zones,timezone,timezones
5|单位|units,unit conversion
5|二维码|qr code,qr codes
5|密码|password,passwords
5|清单|list,lists
5|JSON|json
5|XML|xml
5|YAML|yaml
5|Windows|windows
5|MCP|mcp
5-|工具|tool,tools,toolkit,utility,utilities,assistant,helper
5-|格式|format,formats
5-|服务|service,services
5-|资源|resources,resource
5-|字段|field,fields
5-|记录|record,records
)zh";
// Label suffix, predicate, English expressions and derivations.
static constexpr auto verbs = LR"zh(
生成|生成|generate,generator,generation,produce,producer,create,creator,creation,make,maker,build,builder,craft,generate automatically
编写|编写|write,writer,author,draft,compose,composition
整理|整理|organize,organizer,organise,sort,collect,collection,curate,curator,consolidate,arrange
提取|提取|extract,extractor,extraction,pull out,parse,parser,capture
分析|分析|analyze,analyse,analysis,analyzer,analytics,assess,assessment,explore
检索|检索|search,searcher,find,finder,look up,lookup,locate,discover,discovery,retrieve,retrieval
检查|检查|check,checker,inspect,inspection,detect,detection,detector,scan,scanner,lint,linter
校验|校验|validate,validator,validation,verify,verification,verifier
审查|审查|review,reviewer,audit,auditor,examine
测试|测试|test,tester,testing
调试|调试|debug,debugger,debugging
修复|修复|fix,fixer,repair,troubleshoot,resolve
重构|重构|refactor,refactoring
优化|优化|optimize,optimise,optimizer,optimization,improve,tune,tuning,enhance,speed up
规划|规划|plan,planner,planning
设计|设计|design,designer
预测|预测|predict,prediction,predictor,forecast,forecasting
绘制|绘制|plot,plotting,draw,render,renderer,chart
可视化|可视化展示|visualize,visualise,visualization,visualizer,visualisation
对比|比较|compare,comparison,comparator,contrast,diff,benchmark
评估|评估|evaluate,evaluation,evaluator,grade,score,measure,measurement
匹配|匹配|match,matcher,cross match,align
翻译|翻译|translate,translation,translator,localize,localization
摘要|总结|summarize,summarise,summary,summarizer,distill,condense
润色|润色|polish,proofread,proofreading,proofreader,revise,refine
改写|改写|rewrite,rewriter,paraphrase,simplify
编辑|编辑|edit,editor,editing,modify
转写|转写|transcribe,transcription
识别|识别|recognize,recognition,identify,read
处理|处理|process,processing,handle
格式化|格式化|format,formatter,formatting,reformat
排版|排版|typeset,typesetting,layout
转换|转换|convert,converter,conversion,transform,transformation,turn into,turn
导出|导出|export,exporter,output
导入|导入|import,importer
下载|下载|download,downloader
上传|上传|upload,uploader
合并|合并|merge,merger,combine,join
拆分|拆分|split,splitter,divide,separate
压缩|压缩|compress,compression,compressor,zip
裁剪|裁剪|crop,cropping
去重|去除重复的|deduplicate,deduplication,dedupe
清理|清理|clean,cleaner,cleanup,clean up,cleaning,purge
重命名|重命名|rename,renamer,renaming
同步|同步|sync,synchronize,synchronization
备份|备份|backup,back up,backing up
恢复|恢复|restore,recover,recovery
监测|监测|monitor,watch,monitoring,watcher
跟踪|跟踪|track,tracker,trace,tracing
管理|管理|manage,management,manager,maintain
调度|安排|schedule,scheduler
自动化|自动处理|automate,automation,automating
抓取|抓取|scrape,scraper,scraping,crawl,crawler,fetch,fetcher
推送|发送|send,notify,push,deliver
部署|部署|deploy,deployment
安装|安装|install,installer,installation
配置|配置|configure,setup,set up
运行|运行|execute,run,runner
分类|分类整理|classify,classification,classifier,categorize,tag,tagging
训练|训练|train,training
仿真|模拟|simulate,simulation,simulator
推荐|推荐|recommend,recommendation,suggest
计算|计算|calculate,calculation,calculator,compute
汇总|汇总|aggregate,report,reporting
更新|更新|update,upgrade,refresh
讲解|讲解|explain,teach,explanation
发布|发布|publish,publication,release
记录|记录|record,log
搜索|搜索|browse,browsing
估算|估算|estimate,estimation,estimator
标注|标注|annotate,annotation,label,flag
排序|排序|rank,ranking,prioritize,prioritise
调整尺寸|调整尺寸|resize,resizer,scale
诊断|诊断|diagnose,diagnosis,diagnostic,diagnostics
对齐|对齐|synchronize with
移除|移除|remove,removal,delete
修图|修饰|retouch,retouching
扩展|扩展|expand,expansion,extend
改进|改进|enhance quality
维护|维护|maintenance
归档|归档|archive,archiving
核对|核对|cross check,double check
定位|定位|pinpoint
回复|回复|reply,respond,response
抽样|抽样|sample,sampling
托管|托管|hosting,host
校准|校准|calibrate,calibration
分类|分类整理|group,grouping,categorise
提炼|提炼|highlight,highlights
剪辑|剪辑|trim,cut,splice
改进|改进|polisher
规范化|规范化|standardize,standardise,normalize,normalise
)zh";
} // namespace Chinese
