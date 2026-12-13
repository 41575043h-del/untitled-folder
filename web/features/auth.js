function auth(signup=false){
 show(signup?'建立帳號':'歡迎回來',state.authForms[Number(signup)],async d=>{if(signup&&d.password!==d.confirm)throw Error('兩次密碼不同');await api({...d,op:signup?'signup':'login'})},signup?'註冊':'登入');
}
$('account').onclick=async()=>{if(!state.user)return auth();try{await api({op:'logout',mine:false});mine=false;render()}catch(e){alert(e.message)}};
